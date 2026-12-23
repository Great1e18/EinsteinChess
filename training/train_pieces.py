"""Compare three mover-relative encodings on identical paired games."""
import argparse
import csv
from pathlib import Path

import numpy as np
from train_mlp import export, forward, loss, train


def augment(x, rng):
    out = x.copy()
    stride = 3 if x.shape[1] == 36 else 5
    pieces = out[:, :12*stride].reshape(-1, 2, 6, stride)
    flip, own, other = rng.integers(2, size=(3, len(x))).astype(bool)
    pieces[flip, :, :, 1:3] = pieces[flip, :, :, 2:0:-1]
    for side, mask in enumerate((own, other)):
        pieces[mask, side] = pieces[mask, side, ::-1]
    return out


def load(path, with_search=False):
    columns = [0, 1, 2, 3, *range(5, 77)]
    if with_search:
        columns.append(77)
    header = ["pair", "swap", "red_win", "turn", "cells", *(f"x{i}" for i in range(72))]
    with path.open() as stream:
        fields = stream.readline().strip().split(",")
    if fields != header + ["search_win"] and (with_search or fields != header):
        raise ValueError("Unexpected piece features or missing search_win")
    raw = np.loadtxt(path, delimiter=",", skiprows=1, usecols=columns, ndmin=2,
                     converters={3: lambda c: {"R": 1, "B": 0}[c]}, encoding="utf8")
    ids = np.unique(raw[:, 0])
    if len(ids) < 10:
        raise ValueError("At least 10 pairs are required for the 80/10/10 split")
    if not np.isfinite(raw[:, :76]).all() or not np.isin(raw[:, 1:3], [0, 1]).all():
        raise ValueError("Expected finite features and binary swap and red_win")
    if len(np.unique(raw[:, :2], axis=0)) != 2*len(ids):
        raise ValueError("Missing paired game")
    np.random.default_rng(73102).shuffle(ids)
    groups = np.split(ids, [8*len(ids)//10, 9*len(ids)//10])
    masks = [np.isin(raw[:, 0], g) for g in groups]
    features = raw[:, 4:76]
    labels = raw[:, 2] == raw[:, 3]
    if with_search:
        scores = raw[:, -1]
        if np.any((scores < 0) | (scores > 1)):
            raise ValueError("search_win must be a probability or NaN")
        return features, labels, masks, scores
    return features, labels, masks


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--encodings", default="coords,full,hybrid")
    parser.add_argument("--epochs", type=int, default=30)
    parser.add_argument("--search-lambda", type=float, default=0.0)
    parser.add_argument("--seed", type=int, default=73104)
    parser.add_argument("--decay-every", type=int, default=0, help="halve learning rate every N epochs")
    parser.add_argument("--patience", type=int, default=0, help="stop after N epochs without improvement")
    parser.add_argument("--validation-only", action="store_true", help="skip test metrics during tuning")
    args = parser.parse_args()
    if min(args.seed, args.decay_every, args.patience) < 0:
        parser.error("seed, decay-every and patience must be nonnegative")
    if args.epochs < 1:
        parser.error("epochs must be positive")
    if not 0 <= args.search_lambda <= 1:
        parser.error("search-lambda must be in [0, 1]")
    wanted = set(args.encodings.split(","))
    if not wanted <= {"coords", "full", "hybrid"}:
        parser.error("encodings must be coords, full or hybrid")
    args.output.mkdir(parents=True, exist_ok=True)
    with_search = args.search_lambda > 0
    if with_search:
        full, labels, masks, search_win = load(args.data, with_search=True)
    else:
        full, labels, masks = load(args.data)
        search_win = None
    coords = full[:, :60].reshape(-1, 12, 5)[:, :, :3].reshape(-1, 36)
    for name, x in [("coords", coords), ("full", full[:, :60]), ("hybrid", full)]:
        if name not in wanted:
            continue
        hard = labels.astype(float)
        target = hard
        if with_search:
            usable = ~np.isnan(search_win)
            target = (1 - args.search_lambda) * hard + args.search_lambda * np.where(
                usable, search_win, hard)
        rows, valid = [np.column_stack((target[m], x[m])) for m in masks[:2]]
        print(name, len(rows), len(valid), masks[2].sum(), flush=True)
        with (args.output / (name + ".csv")).open("w", newline="", buffering=1) as history:
            params = train(rows, valid, hidden=(64, 32), symmetric=False, augment=augment,
                           epochs=args.epochs, seed=args.seed, decay_every=args.decay_every,
                           patience=args.patience, history=csv.writer(history))
        export(args.output / (name + ".inc"), params)
        if args.validation_only:
            continue
        test_x, test_y = x[masks[2]], hard[masks[2]]
        logits = forward(test_x, params)[2]
        print("test", loss(test_x, test_y, params, False),
              "Brier", np.mean(((1+np.tanh(logits/2))/2-test_y)**2), flush=True)

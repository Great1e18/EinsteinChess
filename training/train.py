"""Fit P(red wins) = sigmoid(2 * X @ weights / 3) by regularized Newton steps."""
import argparse
from pathlib import Path

import numpy as np

FEATURES = ("count,first,second,mean,leader,progress,corner,capture,forced,choice,"
            "active_corner,active_capture")


def load(path):
    with path.open() as stream:
        if stream.readline().strip() != "pair,swap,red_win," + FEATURES:
            raise ValueError("Unexpected feature order")
        data = np.loadtxt(stream, delimiter=",", ndmin=2)
    pairs, swaps, labels = data[:, :3].T
    keys = np.unique(data[:, :2], axis=0)
    ids = np.unique(pairs)
    if (data.shape[1] != 15 or not np.isfinite(data).all() or len(ids) < 10 or
            not np.isin(labels, [0, 1]).all() or not np.isin(swaps, [0, 1]).all()
            or len(keys) != 2 * len(ids)):
        raise ValueError("Expected finite features and paired games")
    np.random.default_rng(73102).shuffle(ids)
    groups = np.split(ids, [8 * len(ids) // 10, 9 * len(ids) // 10])
    return [data[np.isin(pairs, group), 2:] for group in groups]


def fit(rows, penalty):
    y, x = rows[:, 0], rows[:, 1:] * (2 / 3)
    weights = np.zeros(x.shape[1])
    ridge = len(y) * penalty
    for _ in range(30):
        p = (1 + np.tanh(x @ weights / 2)) / 2
        gradient = x.T @ (p - y) + ridge * weights
        hessian = x.T @ ((p * (1 - p))[:, None] * x) + ridge * np.eye(len(weights))
        step = np.linalg.solve(hessian, gradient)
        weights -= step
        if np.linalg.norm(step) < 1e-8:
            return weights
    raise RuntimeError("Newton iteration did not converge")


def metrics(rows, weights):
    y = rows[:, 0]
    logits = rows[:, 1:] @ weights * (2 / 3)
    loss = np.mean(np.logaddexp(0, logits) - y * logits)
    brier = np.mean(((1 + np.tanh(logits / 2)) / 2 - y) ** 2)
    return float(loss), float(brier)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    train, valid, test = load(args.data)
    print("rows", len(train), len(valid), len(test))
    candidates = []
    for penalty in (1e-5, 1e-4, 1e-3, 1e-2):
        weights = fit(train, penalty)
        loss, _ = metrics(valid, weights)
        print("validation", penalty, loss)
        candidates.append((loss, penalty, weights))
    _, penalty, weights = min(candidates, key=lambda item: item[0])
    print("selected", penalty, "test log loss / Brier", metrics(test, weights))
    # Keep the C++ hand-set model as an independent reference.
    hand = np.array([.18, -.42, -.09, -.06, .12, .23, .65, .24, -.13, .08, 1.3, .18])
    print("hand test log loss / Brier", metrics(test, hand))
    np.savetxt(args.output, weights, fmt="%.17g")

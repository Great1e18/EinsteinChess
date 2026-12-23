"""Fast regression checks for the NumPy training loop."""
import csv
import io
from pathlib import Path
import sys
import tempfile

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "training"))
from train_mlp import loss, train
from train_pieces import load


def fit(**options):
    # Contradictory targets make the first epoch best on validation.
    rows = np.array([[1., 0.]] * 4)
    valid = np.array([[0., 0.]])
    history = io.StringIO()
    params = train(rows, valid, symmetric=False, history=csv.writer(history), **options)
    records = list(csv.DictReader(history.getvalue().splitlines()))
    assert np.isclose(float(records[0]["train_loss"]), loss(rows[:, 1:], rows[:, 0], params, False))
    assert np.isclose(float(records[0]["validation_loss"]), loss(valid[:, 1:], valid[:, 0], params, False))
    return params, records


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "positions.csv"
        header = "pair,swap,red_win,turn,cells," + ",".join(f"x{i}" for i in range(72)) + ",search_win"
        rows = [f"{i},{swap},1,R,board," + "0," * 72 + "nan"
                for i in range(10) for swap in (0, 1)]
        path.write_text("\n".join([header, *rows]))
        _, _, masks, scores = load(path, with_search=True)
        assert [m.sum() for m in masks] == [16, 2, 2] and np.isnan(scores).all()
        for bad in (rows[:2], rows[:-1], [rows[0].replace("nan", "1.2"), *rows[1:]],
                    [rows[0].replace("0,0,1", "0,2,1"), *rows[1:]]):
            path.write_text("\n".join([header, *bad]))
            with np.testing.assert_raises(ValueError):
                load(path, with_search=True)

    first, _ = fit(epochs=1)
    best, log = fit(epochs=10, patience=2, decay_every=2)
    assert [float(row["learning_rate"]) for row in log] == [.002, .002, .001]
    for a, b in zip(first, best):
        np.testing.assert_array_equal(a, b)
    other, log = fit(epochs=4, seed=42)
    assert len(log) == 4 and not np.array_equal(first[0], other[0])

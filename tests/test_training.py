"""Fast regression checks for the NumPy training loop."""
import csv
import io
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "training"))
from train_mlp import loss, train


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
    first, _ = fit(epochs=1)
    best, log = fit(epochs=10, patience=2, decay_every=2)
    assert [float(row["learning_rate"]) for row in log] == [.002, .002, .001]
    for a, b in zip(first, best):
        np.testing.assert_array_equal(a, b)
    other, log = fit(epochs=4, seed=42)
    assert len(log) == 4 and not np.array_equal(first[0], other[0])

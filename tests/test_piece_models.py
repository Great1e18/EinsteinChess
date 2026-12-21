"""Check exported C++ predictions against NumPy on both turns."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np


def check(build):
    data = subprocess.check_output([build/"einstein-dataset", "5", "73101", "--pieces"], text=True)
    rows = list(csv.DictReader(data.splitlines()))
    x = np.array([[float(r[f"x{i}"]) for i in range(72)] for r in rows])
    sign = np.array([1 if r["turn"] == "R" else -1 for r in rows])
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/"boards.csv"
        path.write_text("group,turn,dice,cells\n" + "".join(
            f"check,{r['turn']},1,{r['cells']}\n" for r in rows))
        for name, n in (("coords", 36), ("full", 60), ("hybrid", 72)):
            weights = Path(__file__).resolve().parents[1]/"src/ai/evaluation/weights"/(name+".inc")
            values = np.fromstring("".join(weights.read_text().splitlines()[1:])
                                   .replace("{", "").replace("},", "").rstrip(","), sep=",")
            features = x[:, :n] if n != 36 else x[:, :60].reshape(-1, 12, 5)[:, :, :3].reshape(-1, 36)
            for width in (64, 32, 1):
                size = features.shape[1]*width
                features = features @ values[:size].reshape(-1, width) + values[size:size+width]
                values = values[size+width:]
                if width > 1:
                    features = np.maximum(0, features)
            assert not values.size
            out = subprocess.check_output([build/"einstein-benchmark", path, name, "0"], text=True)
            actual = [float(r["result"]) for r in csv.DictReader(out.splitlines())]
            np.testing.assert_allclose(actual, sign*np.tanh(features[:, 0]/2), atol=1e-10, rtol=0)


if __name__ == "__main__":
    check(Path(sys.argv[1]))

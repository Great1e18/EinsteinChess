"""Compare fixed-depth decisions, including ties and grouped chance outcomes."""
import csv
from pathlib import Path
import subprocess
import sys

POSITIONS = Path(__file__).resolve().parents[1] / "experiments/positions/v1.csv"


def search(method, evaluator, depth):
    name = f"{method}:{evaluator}:depth={depth}"
    data = subprocess.check_output([sys.argv[1], POSITIONS, name, "0"], text=True)
    rows = list(csv.DictReader(data.splitlines()))
    assert len(rows) == 100
    return rows


if __name__ == "__main__":
    for depth in (3, 4):
        for evaluator in ("material", "linear", "trained", "mlp", "coords", "full", "hybrid"):
            reference = search("emm", evaluator, depth)
            for mode in ("star1", "ordered"):
                actual = search(mode, evaluator, depth)
                for a, b in zip(reference, actual):
                    for field in ("id", "depth", "score", "result"):
                        assert a[field] == b[field], (field, a, b)
                    assert int(b["nodes"]) <= int(a["nodes"])
                assert sum(int(r["cutoffs"]) for r in actual) > 0

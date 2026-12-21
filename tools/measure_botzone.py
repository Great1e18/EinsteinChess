"""Measure process launch through response and exit on the fixed position set."""
import argparse
import csv
import json
from pathlib import Path
import statistics
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def measure(exe, row):
    color = int(row["turn"] == "B")
    values = [0 if c == "." else (ord(c.upper()) - 64) * (-1 if c.islower() else 1)
              for c in row["cells"]]
    board = [values[i:i+5] for i in range(0, 25, 5)]
    layout = dict(phase="layout", color=color)
    move = dict(phase="move", color=color, board=board, dice=int(row["dice"]))
    data = json.dumps(dict(requests=[layout, move], responses=[{"code": 0}])) + "\n"
    start = time.perf_counter_ns()
    output = subprocess.check_output([exe], input=data, text=True, timeout=5)
    elapsed = (time.perf_counter_ns() - start) / 1e6
    response = json.loads(output)["response"]
    if len(output.splitlines()) != 1 or set(response) != {"x0", "x1", "y0", "y1"}:
        raise ValueError("Invalid move response")
    return elapsed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    args = parser.parse_args()
    with (ROOT/"experiments/positions/v1.csv").open() as stream:
        times = sorted(measure(args.exe.resolve(), row) for row in csv.DictReader(stream))
    print(f"{len(times)} processes, median {statistics.median(times):.3f} ms, "
          f"max {max(times):.3f} ms, over 1000 ms: {sum(t > 1000 for t in times)}")

"""Rebuild paired summaries from the per-game CSV files of one run."""
import csv
import itertools
import json
import math
import statistics
import sys
from pathlib import Path


def analyze(folder):
    config = json.loads((folder / "config.json").read_text())
    players = config["strategies"]
    totals = {p: 0 for p in players}
    matrix = {}
    summary = []
    for i, (a, b) in enumerate(itertools.combinations(players, 2)):
        scores = []
        timeouts = [0, 0]
        with (folder / "matches" / f"{i:03}.csv").open() as stream:
            rows = csv.DictReader(stream)
            for pair in range(config["pairs"]):
                wins = 0
                scenario = None
                for side in ("red", "blue"):
                    r = next(rows, None)
                    if not r or (r["a"], r["b"], r["pair_id"], r["a_color"]) != (a,b,str(pair),side):
                        raise ValueError(f"Missing or mismatched pair {pair}: {a}, {b}")
                    current = tuple(r[k] for k in ("dice_seed","a_seed","b_seed","red_layout","blue_layout"))
                    if scenario and current != scenario:
                        raise ValueError("Pair conditions differ")
                    scenario = current
                    win = r["winner_slot"] == "A"
                    wins += win
                    if r["reason"] == "timeout":
                        timeouts[int(win)] += 1
                scores.append(wins / 2)
            if next(rows, None):
                raise ValueError("Unexpected extra rows")
        n = len(scores)
        rate = statistics.mean(scores)
        se = statistics.stdev(scores) / math.sqrt(n) if n > 1 else 0
        ci = [max(0, rate-1.96*se), min(1, rate+1.96*se)] if n >= 30 and se else ["",""]
        summary.append([a,b,2*n,rate,*ci,*timeouts])
        matrix[a,b], matrix[b,a] = rate, 1-rate
        totals[a] += rate
        totals[b] += 1-rate
    with (folder / "summary.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["a","b","games","a_rate","ci_low","ci_high","a_timeouts","b_timeouts"])
        writer.writerows(summary)
    with (folder / "matrix.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["strategy",*players,"overall"])
        for p in players:
            writer.writerow([p,*(matrix.get((p,q),"") for q in players),totals[p]/(len(players)-1)])


if __name__ == "__main__":
    analyze(Path(sys.argv[1]))

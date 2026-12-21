"""Repeat a benchmark suite on a frozen CSV and summarize by sampling group."""
import argparse
from collections import Counter, defaultdict
import csv
import datetime
import hashlib
import json
import math
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import tempfile

from run_experiment import ROOT, git


def summarize(rows, output):
    groups = defaultdict(list)
    for row in rows:
        groups[row["strategy"], row["budget_ms"], row["group"]].append(row)
    with output.open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["strategy", "budget_ms", "group", "samples", "median_us",
                         "p95_us", "depth_counts", "median_nodes", "median_rollouts",
                         "max_us", "over_budget", "median_iterations"])
        for key, samples in groups.items():
            times = sorted(float(r["us"]) for r in samples)
            depths = Counter(r["depth"] for r in samples)
            limit = int(key[1]) * 1000
            writer.writerow([*key, len(times), statistics.median(times),
                             times[math.ceil(.95 * len(times))-1], json.dumps(depths),
                             statistics.median(int(r["nodes"]) for r in samples),
                             statistics.median(int(r["rollouts"]) for r in samples),
                             times[-1], sum(t > limit for t in times) if limit else "",
                             statistics.median(int(r["iterations"]) for r in samples)])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("config", type=Path)
    parser.add_argument("--exe", type=Path, default=ROOT/"build/macos-release/einstein-benchmark")
    parser.add_argument("--smoke", action="store_true")
    args = parser.parse_args()
    cfg = json.loads(args.config.read_text())
    exe = args.exe.resolve(strict=True)
    positions = ROOT/"experiments/positions/v1.csv"
    base = Path(tempfile.mkdtemp()) if args.smoke else args.config.resolve().parent/"runs"
    now = datetime.datetime.now(datetime.timezone.utc)
    folder = base / now.strftime("%Y%m%dT%H%M%S%fZ")
    folder.mkdir(parents=True)
    print(folder, flush=True)
    if args.smoke:
        cfg["rounds"] = 1
        cfg["cases"] = [[name, min(ms, 2)] for name, ms in cfg["cases"]]
    shutil.copyfile(positions, folder/"positions.csv")
    metadata = dict(config=cfg, smoke=args.smoke, platform=platform.platform(),
                    git_commit=git("rev-parse", "HEAD"), dirty=bool(git("status", "--porcelain")),
                    binary=str(exe), sha256=hashlib.sha256(exe.read_bytes()).hexdigest())
    (folder/"metadata.json").write_text(json.dumps(metadata, indent=2))
    rows = []
    for repeat in range(cfg["rounds"]):
        cases = cfg["cases"]
        for index, (name, ms) in enumerate(cases if repeat % 2 == 0 else reversed(cases)):
            path = folder / f"{repeat}-{index}.csv"
            with path.open("w") as out:
                subprocess.run([exe, folder/"positions.csv", name, str(ms)], stdout=out, check=True)
            with path.open() as stream:
                batch = list(csv.DictReader(stream))
            if len(batch) != 100:
                raise ValueError("Expected 100 positions")
            rows.extend(batch)
    summarize(rows, folder/"summary.csv")
    (folder/"COMPLETE").touch()


if __name__ == "__main__":
    main()

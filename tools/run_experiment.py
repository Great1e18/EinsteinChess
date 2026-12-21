"""Run all unordered matchups in a JSON experiment with a local Arena executable."""
import argparse
import csv
import shutil
import datetime
import hashlib
import itertools
import json
import platform
import re
import subprocess
import tempfile
from pathlib import Path

from analyze_results import analyze

ROOT = Path(__file__).resolve().parents[1]


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def recover(path, cfg, a, b):
    """Keep only newline-terminated pairs, preserving a copy before repair."""
    if not path.exists():
        return 0
    lines = path.read_bytes().splitlines(keepends=True)
    closed = len(lines) - int(bool(lines) and not lines[-1].endswith(b"\n"))
    pairs = max(0, (closed - 1) // 2)
    if pairs > cfg["pairs"]:
        raise ValueError("Too many pairs")
    keep = 1 + pairs * 2 if pairs else 0
    rows = csv.DictReader(line.decode() for line in lines[:keep])
    ms = cfg.get("time_ms") or 0
    reserve = cfg.get("reserve_ms")
    us = ms * 50 if reserve is None else reserve * 1000
    for i in range(2 * pairs):
        row = next(rows)
        expected = (a, b, str(i//2), ("red", "blue")[i%2], str(cfg["seed"]), str(ms), str(us))
        fields = ("a", "b", "pair_id", "a_color", "seed", "time_ms", "reserve_us")
        if (tuple(row[k] for k in fields) != expected or None in row.values()
                or None in row or row["winner_slot"] not in ("A", "B")):
            raise ValueError(f"Invalid checkpoint row {i} in {path}")
    if len(lines) != keep:
        backup = path.with_suffix(".csv.bak")
        if not backup.exists():
            shutil.copyfile(path, backup)
        if keep:
            tmp = path.with_suffix(".tmp")
            tmp.write_bytes(b"".join(lines[:keep]))
            tmp.replace(path)
        else:
            path.unlink()
    return pairs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("config", type=Path)
    parser.add_argument("--arena", type=Path, default=ROOT/"build/macos-release/einstein-arena")
    parser.add_argument("--smoke", action="store_true", help="one pair per matchup in temporary storage")
    parser.add_argument("--resume", type=Path, help="incomplete run directory")
    parser.add_argument("--allow-rebuild", action="store_true", help="allow a reviewed binary change")
    args = parser.parse_args()
    cfg = json.loads(args.config.read_text())
    if args.smoke:
        cfg.update(pairs=1, time_ms=10, reserve_ms=1, smoke=True)
    players = cfg["strategies"]
    if (not re.fullmatch(r"[\w-]+", cfg["name"]) or len(players)<2 or
            len(set(players)) != len(players) or not isinstance(players, list)):
        parser.error("Use a short name and at least two distinct strategies")
    exe = args.arena.resolve(strict=True)
    now = datetime.datetime.now(datetime.timezone.utc)
    base = Path(tempfile.mkdtemp(prefix="einstein-")) if args.smoke else args.config.resolve().parent / "runs"
    folder = base / (cfg["name"]+"-"+now.strftime("%Y%m%dT%H%M%S%fZ"))
    if args.resume:
        folder = args.resume.resolve(strict=True)
        if args.smoke or (folder/"COMPLETE").exists() or json.loads((folder/"config.json").read_text()) != cfg:
            parser.error("Expected an unfinished run with matching configuration")
    else:
        (folder/"matches").mkdir(parents=True)
        (folder/"logs").mkdir()
        (folder/"config.json").write_text(json.dumps(cfg,indent=2))
    print(folder, flush=True)
    cache = exe.parent/"CMakeCache.txt"
    build = {}
    if cache.exists():
        for line in cache.read_text().splitlines():
            if line.startswith(("CMAKE_CXX_COMPILER:", "CMAKE_BUILD_TYPE:", "CMAKE_CXX_FLAGS:")):
                key, value = line.split("=",1)
                build[key.split(":")[0]] = value
    metadata = dict(schema=2, started=now.isoformat(), git_commit=git("rev-parse","HEAD"),
                    git_dirty=bool(git("status","--porcelain")), platform=platform.platform(),
                    binary=str(exe), sha256=hashlib.sha256(exe.read_bytes()).hexdigest(), build=build)
    if args.resume:
        original = json.loads((folder/"metadata.json").read_text())
        if original["platform"] != metadata["platform"]:
            parser.error("Platform changed")
        if original["sha256"] != metadata["sha256"] and not args.allow_rebuild:
            parser.error("Arena binary changed. Review changes before using --allow-rebuild")
        with (folder/"resumes.jsonl").open("a") as log:
            print(json.dumps(metadata), file=log)
    else:
        (folder/"metadata.json").write_text(json.dumps(metadata,indent=2))
    for i,(a,b) in enumerate(itertools.combinations(players,2)):
        path = folder/"matches"/f"{i:03}.csv"
        start = recover(path, cfg, a, b) if args.resume else 0
        if start == cfg["pairs"]:
            continue
        cmd = [str(exe),"--progress","--a",a,"--b",b,"--pairs",str(cfg["pairs"]),"--seed",str(cfg["seed"]),
               "--csv",str(path),"--resume-from",str(start)]
        for key in ("time_ms","reserve_ms"):
            if cfg.get(key) is not None:
                cmd += ["--"+key.replace("_","-"),str(cfg[key])]
        with (folder/"logs"/f"{i:03}.log").open("a") as log:
            subprocess.run(cmd,stdout=log,check=True)
    analyze(folder)
    (folder / "COMPLETE").touch()


if __name__ == "__main__":
    main()

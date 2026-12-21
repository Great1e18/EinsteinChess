"""Run all unordered matchups in a JSON experiment with a local Arena executable."""
import argparse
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


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("config", type=Path)
    parser.add_argument("--arena", type=Path, default=ROOT/"build/macos-release/einstein-arena")
    parser.add_argument("--smoke", action="store_true", help="one pair per matchup in temporary storage")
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
    folder.mkdir(parents=True)
    (folder/"matches").mkdir()
    (folder/"logs").mkdir()
    print(folder,flush=True)
    (folder/"config.json").write_text(json.dumps(cfg,indent=2))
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
    (folder/"metadata.json").write_text(json.dumps(metadata,indent=2))
    for i,(a,b) in enumerate(itertools.combinations(players,2)):
        cmd = [str(exe),"--progress","--a",a,"--b",b,"--pairs",str(cfg["pairs"]),"--seed",str(cfg["seed"]),
               "--csv",str(folder/"matches"/f"{i:03}.csv")]
        for key in ("time_ms","reserve_ms"):
            if cfg.get(key) is not None:
                cmd += ["--"+key.replace("_","-"),str(cfg[key])]
        with (folder/"logs"/f"{i:03}.log").open("w") as log:
            subprocess.run(cmd,stdout=log,check=True)
    analyze(folder)
    (folder / "COMPLETE").touch()


if __name__ == "__main__":
    main()

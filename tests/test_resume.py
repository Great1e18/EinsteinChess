"""Compare a resumed deterministic run with an uninterrupted one."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]

if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        config = Path(tmp)/"test.json"
        config.write_text(json.dumps(dict(name="test", pairs=4, seed=42,
                                          strategies=["random", "greedy"])))
        cmd = [sys.executable, ROOT/"tools/run_experiment.py", config, "--arena", sys.argv[1]]
        folder = Path(subprocess.check_output(cmd, text=True).strip())
        path = folder/"matches/000.csv"
        original = path.read_bytes().splitlines(keepends=True)
        (folder/"COMPLETE").unlink()
        path.write_bytes(b"".join(original[:6]) + original[6][:20])
        subprocess.run(cmd + ["--resume", folder], check=True)
        def gameplay(lines):
            return [line.split(b",")[:18] for line in lines]
        assert gameplay(original) == gameplay(path.read_bytes().splitlines())
        assert path.read_bytes().startswith(b"".join(original[:5]))
        assert (folder/"COMPLETE").exists()

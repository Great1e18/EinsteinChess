"""Emit the selected submission profile without the CLI, factory or Arena."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCES = [
    "src/core/board.cpp",
    "src/core/rules.cpp",
    "src/ai/evaluation/evaluator.cpp",
    "src/ai/evaluation/material_distance.cpp",
    "src/ai/search/expectiminimax.cpp",
    "src/ai/strategies/expectiminimax_strategy.cpp",
    "src/botzone/protocol.cpp",
    "apps/botzone/main.cpp",
]


def expand(path, seen):
    if path in seen:
        return
    seen.add(path)
    yield f"// {path.relative_to(ROOT).as_posix()}\n"
    for line in path.read_text(encoding="utf-8").splitlines(keepends=True):
        match = re.fullmatch(r'\s*#include "([^"]+)"\s*', line)
        if match and match[1] != "jsoncpp/json.h":
            yield from expand(ROOT / "src" / match[1], seen)
        else:
            yield line
    yield "\n"


if __name__ == "__main__":
    seen = set()
    output = ROOT / "dist" / "bot.cpp"
    output.parent.mkdir(exist_ok=True)
    source = "".join(line for name in SOURCES for line in expand(ROOT / name, seen))
    output.write_text(source, encoding="utf-8")
    print(output)

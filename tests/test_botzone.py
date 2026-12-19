"""Smoke-test the submitted binary with layout and both move directions."""
import json
import subprocess
import sys


def run(requests, responses):
    line = json.dumps(dict(requests=requests, responses=responses)) + "\n"
    result = subprocess.check_output([sys.argv[1]], input=line, text=True)
    return json.loads(result)["response"]


if __name__ == "__main__":
    for color in (0, 1):
        layout = {"phase": "layout", "color": color}
        assert run([layout], []) == {"code": 0}
        board = [[0] * 5 for _ in range(5)]
        board[3][4] = 1
        board[0][1] = -1
        move = dict(phase="move", color=color, board=board, dice=1)
        expected = (0, 1, 0, 0) if color else (3, 4, 4, 4)
        assert run([layout, move], [{"code": 0}]) == dict(zip(("x0", "y0", "x1", "y1"), expected))

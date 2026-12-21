"""Smoke-test the submitted binary with layout and both move directions."""
import json
import subprocess
import sys


def run(requests, responses):
    line = json.dumps(dict(requests=requests, responses=responses)) + "\n"
    result = subprocess.check_output([sys.argv[1]], input=line, text=True)
    assert len(result.splitlines()) == 1 and set(json.loads(result)) == {"response"}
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
    for invalid in ("{}", "broken", json.dumps(dict(requests=[dict(move, dice=7)], responses=[])),
                    json.dumps(dict(requests=[dict(move, board=[])], responses=[]))):
        result = subprocess.run([sys.argv[1]], input=invalid+"\n", text=True, capture_output=True)
        assert result.returncode != 0 and not result.stdout

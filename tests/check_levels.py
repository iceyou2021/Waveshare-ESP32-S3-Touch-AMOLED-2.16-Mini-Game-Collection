"""Check the actual Sokoban maps for equal box/goal counts and solvability."""
from collections import deque
from pathlib import Path
import re

source = (Path(__file__).resolve().parents[1] / 'src/games.cpp').read_text(encoding='utf-8')
block = source.split('static const char *ROOMS', 1)[1].split('};', 1)[0]
levels = [re.findall(r'"([# .@$*+]+)"', row) for row in re.findall(r'\{([^{}]+)\}', block)]
assert len(levels) == 4
for number, rows in enumerate(levels, 1):
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), (number, rows)
    board = ''.join(rows)
    player = next(i for i, c in enumerate(board) if c in '@+')
    boxes = tuple(i for i, c in enumerate(board) if c in '$*')
    goals = {i for i, c in enumerate(board) if c in '.*+'}
    assert len(boxes) == len(goals), (number, len(boxes), len(goals))
    queue = deque([(player, boxes, 0)])
    seen = {(player, boxes)}
    while queue:
        p, b, moves = queue.popleft()
        if set(b) == goals:
            print(f'Level {number}: solved in {moves} moves ({len(seen)} states)')
            break
        for delta in (-8, 1, 8, -1):
            n = p + delta
            if not 0 <= n < 64 or board[n] == '#':
                continue
            new_boxes = b
            if n in b:
                dest = n + delta
                if not 0 <= dest < 64 or board[dest] == '#' or dest in b:
                    continue
                new_boxes = tuple(sorted(dest if x == n else x for x in b))
            state = (n, new_boxes)
            if state not in seen:
                seen.add(state)
                queue.append((n, new_boxes, moves + 1))
    else:
        raise AssertionError(f'Level {number} is unsolvable')

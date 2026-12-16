"""Verify every checked-in Sokoban level using a minimum-push search."""
from collections import deque
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
original = (ROOT / 'src/games.cpp').read_text(encoding='utf-8').split('static const char *ROOMS', 1)[1].split('};', 1)[0]
extra = (ROOT / 'include/sokoban_levels.h').read_text(encoding='utf-8').split('EXTRA_ROOMS', 1)[1].split('};', 1)[0]
levels = []
for block in (original, extra):
    levels.extend(re.findall(r'"([# .@$*+]+)"', row) for row in re.findall(r'\{([^{}]+)\}', block))
assert len(levels) == 16
DIRS = (-8, 1, 8, -1)


def reachable(start, boxes, floor):
    seen, todo = {start}, [start]
    for p in todo:
        for d in DIRS:
            q = p + d
            if q in floor and q not in boxes and q not in seen:
                seen.add(q)
                todo.append(q)
    return seen


for number, rows in enumerate(levels, 1):
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), (number, rows)
    board = ''.join(rows)
    assert sum(c in '@+' for c in board) == 1, number
    floor = {i for i, c in enumerate(board) if c != '#'}
    player = next(i for i, c in enumerate(board) if c in '@+')
    boxes = frozenset(i for i, c in enumerate(board) if c in '$*')
    goals = frozenset(i for i, c in enumerate(board) if c in '.*+')
    assert boxes and len(boxes) == len(goals), number
    assert all(board[i] == '#' for i in range(64) if i // 8 in (0, 7) or i % 8 in (0, 7)), number
    area = reachable(player, boxes, floor)
    queue, seen = deque([(boxes, area, 0)]), {(boxes, min(area))}
    while queue:
        boxes, area, pushes = queue.popleft()
        if boxes == goals:
            print(f'Level {number}: solved in {pushes} pushes ({len(seen)} states)')
            break
        for box in boxes:
            for d in DIRS:
                stand, dest = box - d, box + d
                if stand not in area or dest not in floor or dest in boxes:
                    continue
                updated = (boxes - {box}) | {dest}
                next_area = reachable(box, updated, floor)
                key = (updated, min(next_area))
                if key not in seen:
                    seen.add(key)
                    queue.append((updated, next_area, pushes + 1))
    else:
        raise AssertionError(f'Level {number} is unsolvable')

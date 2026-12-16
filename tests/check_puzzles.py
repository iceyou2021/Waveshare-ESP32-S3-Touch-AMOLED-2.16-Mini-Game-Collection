"""Validate each shipped hint using exact arithmetic and the original four digits."""
import ast
from collections import Counter
from fractions import Fraction
from pathlib import Path
import re

source = (Path(__file__).resolve().parents[1] / 'include/puzzles24.h').read_text(encoding='utf-8')
numbers = [tuple(map(int, row.split(','))) for row in re.findall(r'\{([\d,]+)\}', source)]
hints = re.findall(r'"([\d()+*/-]+)"', source)
assert len(numbers) == len(hints) == 64

def evaluate(node, used):
    if isinstance(node, ast.Constant) and isinstance(node.value, int):
        used.append(node.value)
        return Fraction(node.value)
    assert isinstance(node, ast.BinOp)
    a, b = evaluate(node.left, used), evaluate(node.right, used)
    if isinstance(node.op, ast.Add): return a + b
    if isinstance(node.op, ast.Sub): return a - b
    if isinstance(node.op, ast.Mult): return a * b
    if isinstance(node.op, ast.Div): return a / b
    raise AssertionError('Unexpected operation')

for nums, hint in zip(numbers, hints):
    used = []
    assert evaluate(ast.parse(hint, mode='eval').body, used) == 24, hint
    assert Counter(used) == Counter(nums), (nums, hint)
print(f'All {len(hints)} puzzles and hints verified.')

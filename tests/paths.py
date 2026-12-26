"""Validate playable grids and all interaction radii, without any art dependencies."""
import csv
import re
from pathlib import Path

root = Path(__file__).resolve().parents[1]
source = re.sub(r"\s+", "", (root / "src/adventure.cpp").read_text())
source = source.split("voidpopulate(){")[1].split("voidenter(")[0]
sections = re.split(r"if\(p.area==0\)\{|\}elseif\(p.area==1\)\{|\}else\{", source)[1:]
assert len(sections) == 3
for area, section in enumerate(sections):
    with (root / f"maps/field{area}.csv").open() as f:
        rows = [list(map(int, row)) for row in csv.reader(f)]
    assert len(rows)==252 and all(len(row)==448 and set(row)<={0,1} for row in rows)
    cells = {(x,y) for y,row in enumerate(rows) for x,bit in enumerate(row) if bit}
    def check(x, y, expected=True):
        assert ((int(x)//2, int(y)//2) in cells) == expected, (area, x, y, expected)

    if area == 1:
        # Feet can cross behind the SW pier even when the body overlaps it.
        for x in range(317, 420):
            check(x, 325)
        # Follow the painted curve near both rails and through the middle.
        deck = [(344,305), (398,288), (465,264), (525,241), (584,216), (620,200), (678,180)]
        for (x0,y0),(x1,y1) in zip(deck, deck[1:]):
            for x in range(x0,x1):
                for lane in (0, 17, 36):
                    check(x, y0 + (y1-y0)*(x-x0)/(x1-x0) + lane)
        for x,y in [(268,326),(318,305),(345,368),(386,358),(620,181),
                    (705,225),(390,274),(490,315),(520,222),(560,286)]:
            check(x,y,False)
    else:
        trunks = ([(335,308,286),(548,188,168),(548,395,378),(649,337,320),
                   (762,320,300),(465,475,450)] if area == 0 else [(300,162,150)])
        for x,y,behind in trunks:
            check(x,y,False)
            for u in range(x-14,x+15):
                check(u,behind)
    start = next(iter(cells))
    seen = {start}
    todo = [start]
    while todo:
        x,y = todo.pop()
        for p in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if p in cells and p not in seen:
                seen.add(p)
                todo.append(p)
    assert seen==cells
    points = re.findall(r"add\((\w+),(\d+),(\d+),",section)
    assert len(points)>=8
    for name,x,y in points:
        distance = min(((i*2+1-int(x))**2 + (1.28*(j*2+1-int(y)))**2)**.5 for i,j in seen)
        assert distance <= 42, (name,distance)
    print(f"Map {area}: {len(cells)} walkable cells, {len(points)} interactions reachable")

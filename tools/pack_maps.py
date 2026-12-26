"""Pack the exported Tiled collision layers into one bit per ground cell."""
import csv
from pathlib import Path

root = Path(__file__).resolve().parents[1]
out = root / 'build'
out.mkdir(exist_ok=True)
data = bytearray()
for i in range(3):
    path = root / f'maps/field{i}.csv'
    with path.open() as stream:
        rows = list(csv.reader(stream))
    if len(rows) != 252 or any(len(row) != 448 or set(row) - {'0', '1'} for row in rows):
        raise SystemExit(f'{path} needs 448 x 252 collision cells with tile indices 0 or 1')
    for row in rows:
        for x in range(0, len(row), 8):
            data.append(sum(int(value) << j for j, value in enumerate(row[x:x+8])))
(out / 'ground.bin').write_bytes(data)

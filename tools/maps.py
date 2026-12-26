"""Run uv run --with pillow tools/maps.py to rebuild from world-pixel outlines."""
import csv
import subprocess
from pathlib import Path
from math import dist
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[1]
out = root / "maps"
out.mkdir(exist_ok=True)
targets = [
    [(202,238),(253,211),(99,369),(445,165),(517,272),(797,198),(832,65),(155,451),(657,195)],
    [(99,436),(173,280),(284,354),(484,261),(772,157),(845,268),(810,52),(721,185),(202,373)],
    [(115,441),(187,145),(359,238),(504,133),(677,335),(679,181),(722,130),(798,130),(408,344)],
]
# Each line is one filled polygon. Overlaps join adjoining stretches.
paths = [
"""54 503 102 467 187 425 250 390 230 370 197 357 185 322 213 295 216 277 261 252 273 277 318 290 282 310 284 327 331 346 396 322 460 293 469 272 443 244 423 222 383 198 356 190 424 163 410 110 441 105 468 154 530 157 534 171 480 197 465 217 476 232 528 247 607 212 617 195 598 163 571 149 627 132 718 109 751 86 769 51 883 0 875 48 840 70 799 119 738 143 714 172 712 194 748 205 787 210 804 233 842 250 797 257 739 267 687 235 648 247 610 284 567 302 527 309 483 340 414 364 355 395 322 421 271 433 203 465 181 503
146 248 186 230 174 212 219 198 234 200 260 188 289 199 321 185 362 193 401 191 394 204 316 204 279 228 261 260 216 286 203 266
67 379 80 367 158 343 188 339 208 325 218 352 179 353 125 373 74 389
712 211 779 185 832 185 815 196 790 199 772 223 734 232
188 329 214 280 288 232 360 197 417 179 470 162 532 151 590 157 609 182 560 176 518 185 468 216 428 220 389 242 354 259 356 301 323 316 296 307 268 333 236 349
337 253 398 219 454 215 473 257 450 285 404 302 355 297
482 168 522 144 588 143 639 122 682 120 710 114 734 129 710 176 628 193 599 161 545 161 509 182
610 271 677 246 738 264 805 257 853 250 887 278 895 326 895 503 570 503 476 464 467 405 502 334
363 389 427 362 489 334 522 350 486 421 460 413 415 385
388 393 462 371 514 376 549 479 481 487 411 441
746 207 798 174 845 173 883 181 892 210 841 218 811 198 779 215""",
"""0 492 70 445 81 425 55 404 36 386 81 401 129 385 164 359 181 333 171 308 120 289 85 282 69 270 134 248 180 241 233 219 231 238 205 253 209 278 268 298 283 298 281 306 254 301 252 332 285 339 330 360 326 374 298 364 232 391 226 419 170 453 139 503 0 503
265 333 280 334 307 315 338 302 398 282 465 258 525 235 584 210 620 192 644 179 688 172 686 218 621 249 555 280 480 310 413 335 371 349 352 359 321 364 255 351
669 172 704 156 716 179 688 201 665 206
623 194 642 184 640 155 679 162 712 153 713 129 765 111 793 88 817 66 780 34 823 1 855 1 815 31 849 61 804 98 801 127 870 148 838 171 811 178 813 203 776 215 720 199 716 166 697 164 669 191 635 210
774 202 804 193 852 235 895 250 895 275 841 271 825 239 804 216
""",
"""0 462 72 432 65 421 161 389 255 370 315 353 327 340 254 309 333 267 348 252 311 225 323 216 256 196 182 166 119 157 158 145 108 140 82 127 179 116 192 107 251 122 198 149 214 160 249 159 277 176 345 195 338 208 386 234 368 257 370 278 325 302 368 316 437 295 506 265 580 228 518 188 484 175 475 150 425 163 422 147 484 121 552 105 505 148 528 168 604 194 641 198 689 216 635 254 589 280 617 305 696 303 668 326 731 347 689 358 650 347 591 324 553 299 512 309 440 345 397 379 413 382 346 410 289 403 200 430 126 476 64 503 0 503
596 223 629 188 653 155 624 128 618 109 655 91 721 85 771 95 784 103 777 125 802 128 807 135 766 143 751 135 730 136 730 155 705 158 685 197 666 226
254 171 266 138 296 121 335 127 352 165 337 188 277 180
431 143 464 104 507 94 546 108 520 145
596 287 658 292 723 309 751 326 734 348 660 342""",
]

# Ground obstacles are measured at foot level. Crowns and raised masonry
# belong to the depth-sorted artwork, never the collision footprint.
blocks = [
    [(320,301,349,316),(354,301,398,319),(531,180,561,194),
     (637,91,665,104),(842,198,870,215),(448,464,480,485),
     (534,387,559,401),(637,331,662,344),(753,314,771,326),
     (868,369,894,386),(460,209,529,234),(393,293,435,309),
     (566,307,609,324),(802,213,882,235)],
    [(255,318,280,333),(304,298,338,312),(331,359,358,377),
     (370,349,410,381),(605,175,638,190),(688,213,726,241)],
    [(288,156,310,168),(476,104,493,114),(749,318,769,329)]
]

def verify(rows, points):
    cells = {(x,y) for y,row in enumerate(rows) for x,v in enumerate(row) if v}
    pending = [next(iter(cells))]
    seen = set(pending)
    while pending:
        x,y = pending.pop()
        for p in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if p in cells and p not in seen:
                seen.add(p)
                pending.append(p)
    print(len(cells), 'open, disconnected', sorted(cells-seen)[:10])
    for x,y in points:
        if (x//2,y//2) not in seen:
            near = min((dist((x,y),(2*a+1,2*b+1)), (2*a+1,2*b+1)) for a,b in seen)
            print((x,y),near)
    return cells == seen and all((x//2,y//2) in seen for x,y in points)

tiles = Image.new("RGBA",(4,2),"#da4257")
tiles.paste("#32edaa",(2,0,4,2))
tiles.save(out/"collision.png")
valid = True
for i, outlines in enumerate(paths):
    name = f"field{i}"
    mask = Image.new("1",(896,504))
    for line in outlines.splitlines():
        ImageDraw.Draw(mask).polygon(list(map(int,line.split())),1)
    # Wall runs and rail ends use straight edges rather than round bases.
    barriers = [
        [(465,210,481,204,531,222,570,204,608,190,604,204,529,240,465,222),
         (720,185,748,191,733,168,724,168),
         (795,211,852,225,883,213,882,232,855,243,795,223),
         (351,397,415,364,469,348,458,366,370,409)],
        [(257,317,280,317,310,301,313,310,278,335,257,334),
         (333,361,374,346,383,357,335,380)],
        []
    ]
    for barrier in barriers[i]:
        ImageDraw.Draw(mask).polygon(barrier,0)
    for bounds in blocks[i]:
        ImageDraw.Draw(mask).ellipse(bounds,0)
    rows = [[int(mask.getpixel((2*x+1,2*y+1))) for x in range(448)] for y in range(252)]
    data = ",\n".join(",".join(str(v+1) for v in row) for row in rows)
    (out/f"{name}.tmx").write_text(f'''<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" orientation="orthogonal" renderorder="right-down" width="448" height="252" tilewidth="2" tileheight="2" infinite="0" nextlayerid="3" nextobjectid="1">
 <tileset firstgid="1" name="Collision" tilewidth="2" tileheight="2" tilecount="2" columns="2">
  <image source="collision.png" width="4" height="2"/>
  <tile id="0" type="Blocked"/>
  <tile id="1" type="Open"/>
 </tileset>
 <imagelayer id="1" name="Background" locked="1">
  <image source="../assets/{name}.png" width="896" height="504"/>
 </imagelayer>
 <layer id="2" name="Collision" width="448" height="252" opacity="0.35">
  <data encoding="csv">
{data}
</data>
 </layer>
</map>
''')
    subprocess.run(["tiled","--export-map","csv",name+".tmx",name+".csv"],cwd=out,check=True)
    with (out/f"{name}.csv").open() as f:
        exported = [list(map(int,row)) for row in csv.reader(f)]
    assert exported == rows
    valid &= verify(exported,targets[i])
assert valid

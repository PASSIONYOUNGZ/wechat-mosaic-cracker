"""Read-only, portable square-grid probe and FreeType point sampler."""
import argparse
from collections import Counter
from io import BytesIO
from math import floor
from pathlib import Path
import sys

import freetype as ft
from fontTools.ttLib import TTFont
from PIL import Image


def require(ok, message):
    if not ok:
        raise ValueError(message)


def probe(image, x, y, w, h):
    require(w >= 2 and h >= 2 and x + w <= image.width and y + h <= image.height,
            "probe outside image")
    pixels = image.load()
    cols, rows = Counter(), Counter()
    for j in range(y, y + h):
        for i in range(x, x + w):
            if i > x and abs(pixels[i, j] - pixels[i - 1, j]) >= 40:
                cols[i] += 1
            if j > y and abs(pixels[i, j] - pixels[i, j - 1]) >= 40:
                rows[j] += 1
    require(min(cols.total(), rows.total()) >= 12, "too few edges")
    for step in range(min(128, w // 2, h // 2), 1, -1):
        offsets = []
        for edges in (cols, rows):
            votes = Counter()
            for pos, weight in edges.items():
                votes[pos % step] += weight
            phase, n = votes.most_common(1)[0]
            if n < 0.8 * edges.total() or n <= max(edges.values()):
                break
            offsets.append(phase)
        if len(offsets) == 2:
            print(f"BLOCK={step} GX={offsets[0]} GY={offsets[1]}")
            return
    raise ValueError("no stable square grid")


def face_for(path, index):
    if path.suffix.lower() != ".woff2":
        return ft.Face(BytesIO(path.read_bytes()), index=index)
    # Some bundled FreeType builds cannot open WOFF2 directly.
    data = BytesIO()
    with TTFont(path) as font:
        font.flavor = None
        font.save(data)
    data.seek(0)
    return ft.Face(data, index=index)


def scan(image, a):
    require(1 <= a.count <= 256 and 3 <= a.pitch <= 512 and 8 <= a.px <= 256, "bad text layout")
    require(all(len(s) == a.count for s in a.text), "check character count")
    require(2 <= a.block <= 128 and all(0 <= n < a.block for n in (a.gx, a.gy, a.dx, a.dy)), "bad grid")
    require(all(0 <= n <= 255 for n in (a.paper, a.ink, a.tol)) and a.top > 0, "bad tone or limit")
    starts = ([int(v) for v in a.starts.split(",")] if a.starts else
              [a.x + floor(i * a.pitch + 1e-7) for i in range(a.count + 1)])
    require(len(starts) == a.count + 1 and starts[0] == a.x and starts[-1] <= image.width
            and all(l < r for l, r in zip(starts, starts[1:])), "bad starts")
    top = a.y - int(.86 * a.px + .5)
    bottom = a.y + int(.13 * a.px + .5)
    require(0 <= top <= bottom < image.height, "row outside image")
    def align(start, phase):
        return start + (phase - start) % a.block

    samples = []
    first_y = align(max(0, top - a.dy), a.gy)
    for left, right in zip(starts, starts[1:]):
        cell = []
        first_x = align(max(0, left - a.dx), a.gx)
        for u in range(first_x, right - a.dx, a.block):
            for v in range(first_y, bottom + 1 - a.dy, a.block):
                q = image.getpixel((u + a.block // 2, v + a.block // 2))
                cell.append((u + a.dx - left, v + a.dy - a.y, q))
        require(cell, "empty cell, adjust start or pitch")
        samples.append(cell)

    marks = "，。？！；：、…“”‘’（）,.!?"
    wanted = set("".join(a.text))
    fonts = {}
    path = a.font or a.cache
    files = sorted(path.glob("*.woff2")) if path.is_dir() else [path]
    for file in files:
        face = face_for(file, a.face)
        face.set_pixel_sizes(0, a.px)
        for code, _ in face.get_chars():
            char = chr(code) if code <= 0x10ffff else ""
            if char and (char in wanted or (not a.only and (0x4e00 <= code <= 0x9fff or char in marks))):
                fonts[char] = face
    require(fonts and not (wanted - fonts.keys() - {" "}), "missing candidate glyphs or empty font")
    if " " in wanted:
        fonts[" "] = None
    gray = [int(a.paper + (a.ink - a.paper) * (i / 255) ** 1.31 + .5) for i in range(256)]
    totals = [[0, 0] for _ in a.text]
    scores = [[] for _ in samples]
    for char, face in fonts.items():
        if face:
            face.load_char(char, ft.FT_LOAD_NO_HINTING | ft.FT_LOAD_NO_BITMAP | ft.FT_LOAD_RENDER)
            glyph = face.glyph
            bitmap = glyph.bitmap
            buf, w, h, stride = bitmap.buffer, bitmap.width, bitmap.rows, bitmap.pitch
            left, above = glyph.bitmap_left, glyph.bitmap_top
        for i, cell in enumerate(samples):
            errors = []
            for x, y, observed in cell:
                predicted = a.paper
                if face and 0 <= x - left < w and 0 <= y + above < h:
                    predicted = gray[buf[(y + above) * stride + x - left]]
                errors.append(abs(predicted - observed))
            error = sum(errors)
            scores[i].append((error, char))
            for line, total in zip(a.text, totals):
                if line[i] == char:
                    total[0] += error
                    total[1] += sum(e <= a.tol for e in errors)
    if not a.only:
        for i, row in enumerate(scores):
            row.sort()
            ties = sum(e == row[0][0] for e, _ in row)
            print(f"{i+1:02} x={starts[i]} ties={ties}", *(f"{c}={e}" for e, c in row[:a.top]))
    for line, (error, passed) in zip(a.text, totals):
        print(f"[{line}] within={passed}/{sum(map(len, samples))} sum={error}")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("cache", type=Path)
    modes = p.add_subparsers(dest="mode", required=True)
    for name in ("probe", "scan"):
        mode = modes.add_parser(name)
        mode.add_argument("image", type=Path)
        mode.add_argument("x", type=int)
        mode.add_argument("y", type=int)
    check = modes.choices["probe"]
    check.add_argument("width", type=int)
    check.add_argument("height", type=int)
    match = modes.choices["scan"]
    match.add_argument("pitch", type=float)
    match.add_argument("count", type=int)
    match.add_argument("text", nargs="*")
    match.add_argument("--font", type=Path)
    match.add_argument("--starts")
    match.add_argument("--only", action="store_true", help="score supplied candidates only")
    for key, default in dict(block=16, gx=0, gy=0, dx=0, dy=0, paper=255, ink=24,
                             px=46, face=0, top=18, tol=30).items():
        match.add_argument("--" + key, type=int, default=default)
    a = p.parse_args()
    with Image.open(a.image) as source:
        require(source.width * source.height <= 50_000_000, "image too large")
        require(0 <= a.x < source.width and 0 <= a.y < source.height, "invalid start")
        image = source.convert("L")
    if a.mode == "probe":
        probe(image, a.x, a.y, a.width, a.height)
    else:
        require(not a.only or a.text, "--only needs a candidate")
        scan(image, a)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, IndexError, ft.FT_Exception) as error:
        sys.exit(f"match: {error}")

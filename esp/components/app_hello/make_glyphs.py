"""Generate Tailnote Pixel SC, a two-bit bitmap subset, from a pinned OFL font."""
import argparse
from hashlib import sha256
from pathlib import Path
from PIL import ImageFont

HERE = Path(__file__).resolve().parent
FONT_SHAS = {
    "c89e3fa0aafd8dfc3f68f35e08b1435508472635c72b95b2f8d43e6018df2f08",
    "3baae4d7da5af78133c2db849814e1c0ca962e490f681714922cc499c6aeb355",
}
HEADER = """/* Tailnote Pixel SC, 24x24, 2 bpp. SPDX-License-Identifier: OFL-1.1
 * Derived from Source Han Sans SC Bold 2.004. See OFL.txt.
 * Copyright 2014-2021 Adobe (http://www.adobe.com/), with Reserved Font Name 'Source'.
 * Modified bitmap subset with three custom Latin accents. */
static const struct Letter {unsigned short cp;unsigned char bits[144];} letters[]={
"""


def raster(c, font, missing):
    # This SC release lacks three Polish letters. Draw the marks on open glyphs.
    base = {"ę": "e", "Ż": "Z", "ż": "z"}.get(c, c)
    if c == '|':
        font = font.font_variant(size=20)
    mask, (dx, dy) = font.getmask2(base, mode="L", anchor="ms")
    if (mask.size, bytes(mask)) == missing:
        raise ValueError(f"Unmapped code point U+{ord(c):04X}")
    grid = [0] * 576
    if c == " ":
        return grid
    bbox = mask.getbbox()
    if not bbox:
        raise ValueError(f"Empty glyph U+{ord(c):04X}")
    x0, y0, x1, y1 = bbox
    if max(x1-x0, y1-y0) > 24:
        raise ValueError(f"Glyph overflow U+{ord(c):04X}")
    tx = max(-x0, min(24-x1, 12+dx))
    ty = max(-y0, min(24-y1, 20+dy))
    if c == "ę":
        ty = min(ty, 21-y1)
    if c in "Żż":
        ty = max(ty, 4-y0)
    for i, value in enumerate(bytes(mask)):
        if value:
            x, y = tx+i % mask.size[0], ty+i // mask.size[0]
            grid[y*24+x] = value
    if c in "Żż":
        for y in range(ty+y0-4, ty+y0-1):
            for x in range(10, 13):
                grid[y*24+x] = 255
    if c == "ę":
        for y, xs in enumerate(((14, 15), (13, 14), (13, 14, 16), (14, 15, 16)), ty+y1-1):
            for x in xs:
                grid[24*y+x] = 255

    # Slightly strengthen edges before reducing to four alpha levels.
    result = []
    for i, value in enumerate(grid):
        x = i % 24
        nearby = max(grid[i-1] if x else 0, grid[i+1] if x < 23 else 0,
                     grid[i-24] if i >= 24 else 0, grid[i+24] if i < 552 else 0)
        result.append(min(3, (value + (nearby * 16 // 100) + (value * 6 // 100) + 42) // 85))
    if not any(result):
        raise ValueError(f"Blank bitmap U+{ord(c):04X}")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font", type=Path, help="SourceHanSansSC-Bold.otf, 2.004R")
    source = parser.parse_args().font
    if sha256(source.read_bytes()).hexdigest() not in FONT_SHAS:
        raise SystemExit("Expected Adobe 2.004R SC Bold. No system font fallback is used.")
    font = ImageFont.truetype(str(source), 22, layout_engine=ImageFont.Layout.BASIC)
    tofu = font.getmask(chr(0x10FFFF), mode="L")
    missing = (tofu.size, bytes(tofu))
    codepoints = set(range(32, 127))
    for name in ("app_hello.c", "db.h"):
        codepoints.update(ord(c) for c in (HERE / name).read_text(encoding="utf8") if ord(c) >= 32)
    if max(codepoints) > 65535:
        raise ValueError("Non-BMP character would overflow the ESP code point field")
    lines = []
    for cp in sorted(codepoints):
        pixels = raster(chr(cp), font, missing)
        data = [sum(pixels[i+j] << (j*2) for j in range(4)) for i in range(0, 576, 4)]
        lines.append("{" + str(cp) + ",{" + ",".join(map(str, data)) + "}}")
    (HERE / "letters.h").write_bytes((HEADER + ",\n".join(lines) + "\n};\n").encode("utf8"))
    print(f"{len(lines)} glyphs, {len(lines)*144} bytes of pixels")


if __name__ == "__main__":
    main()


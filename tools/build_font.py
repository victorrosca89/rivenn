#!/usr/bin/env python3
from PIL import Image, ImageDraw, ImageFont
from pathlib import Path

# 8x16 monochrome glyphs, ASCII 32..127. Generated during CI.
font_candidates = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/liberation2/LiberationMono-Regular.ttf",
]
font_path = next((p for p in font_candidates if Path(p).exists()), None)
if not font_path:
    raise SystemExit("No suitable monospace font found")
font = ImageFont.truetype(font_path, 12)
out = []
for code in range(32, 128):
    im = Image.new("L", (8, 16), 0)
    draw = ImageDraw.Draw(im)
    ch = chr(code) if code < 127 else "?"
    draw.text((0, -1), ch, font=font, fill=255, stroke_width=0)
    rows = []
    for y in range(16):
        bits = 0
        for x in range(8):
            if im.getpixel((x, y)) >= 96:
                bits |= 1 << (7 - x)
        rows.append(bits)
    out.append(rows)

p = Path("kernel/src/font.h")
with p.open("w") as f:
    f.write("#pragma once\n#include <stdint.h>\n")
    f.write("static const uint8_t riven_font[96][16] = {\n")
    for rows in out:
        f.write("    {" + ",".join(f"0x{x:02x}" for x in rows) + "},\n")
    f.write("};\n")
print(f"Generated {p}")

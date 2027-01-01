#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Turns Inter (SIL Open Font License 1.1) into include/font_data.h: glyphs with 16 levels of grey, two pixels a byte.
Usage: make_font.py <folder with Inter-*.otf>. Needs Pillow. Only needed to change sizes or letters."""
import sys, pathlib
from PIL import Image, ImageDraw, ImageFont
src = pathlib.Path(sys.argv[1]); out = pathlib.Path(__file__).parent.parent / "include/font_data.h"
TEXT = "".join(map(chr, range(32, 127))) + "\u2212"   # and a real minus sign
FONTS = [("SMALL", "Inter-Medium.otf", 15, TEXT), ("BODY", "Inter-SemiBold.otf", 19, TEXT), ("LARGE", "Inter-Bold.otf", 30, TEXT),
         ("NUMBER", "InterDisplay-Bold.otf", 76, "0123456789"), ("MID", "InterDisplay-Bold.otf", 62, "0123456789"), ("HUGE_", "InterDisplay-Bold.otf", 116, "0123456789")]
L = ["// SPDX-License-Identifier: OFL-1.1", "// Glyphs of Inter, Copyright (c) 2016 The Inter Project Authors (https://github.com/rsms/inter).",
     "// Licence: LICENSES/OFL-1.1-Inter.txt. Made by tools/make_font.py; do not edit.", "#pragma once", "#include <cstdint>",
     "struct Glyph { uint16_t code; uint32_t at; uint8_t w, h; int8_t x, y; uint8_t step; };   // x, y: from the pen at the baseline",
     "struct Font { const uint8_t* bits; const Glyph* glyphs; uint16_t count; uint8_t cap; };   // cap: height of a capital letter"]
for name, file, px, chars in FONTS:
    f = ImageFont.truetype(str(src / file), px); bits, glyphs = bytearray(), []
    digit = max(round(f.getlength(c)) for c in "0123456789")
    for c in chars:
        x0, y0, x1, y1 = f.getbbox(c, anchor="ls"); w, h = x1 - x0, y1 - y0; at = len(bits); step = round(f.getlength(c))
        if c.isdigit(): x0 += (digit - step) // 2; step = digit      # all digits as wide as each other, so numbers do not jitter
        if c == " ": w = h = 0
        if w and h:
            im = Image.new("L", (w, h)); ImageDraw.Draw(im).text((-f.getbbox(c, anchor="ls")[0], -y0), c, 255, f, anchor="ls")
            v = [round(p / 17) for p in im.tobytes()]; v += [0] * (len(v) % 2); bits += bytes(a << 4 | b for a, b in zip(v[::2], v[1::2]))
        glyphs.append(f"{{{ord(c)},{at},{w},{h},{x0},{y0},{step}}}")
    cap = -f.getbbox("H" if "H" in chars else "0", anchor="ls")[1]
    L.append(f"static const uint8_t {name}_BITS[] = {{"); b = [str(v) for v in bits]
    L += [",".join(b[i:i + 60]) + "," for i in range(0, len(b), 60)]
    L += ["};", f"static const Glyph {name}_GLYPHS[] = {{" + ",".join(glyphs) + "};",
          f"static const Font {name} = {{{name}_BITS, {name}_GLYPHS, {len(glyphs)}, {cap}}};"]
out.write_text("\n".join(L) + "\n"); print(out, out.stat().st_size)

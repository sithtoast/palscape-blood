#!/usr/bin/env python3
"""Fetches the window's fonts and emoji pictures into lib/, and its icon. Needs Pillow (with Raqm) and fonttools.

    python3 tools/assets.py CACHE_DIR

Inter stands in for the Mac's San Francisco and Nunito for its rounded face. The emoji are Noto's,
because Blood's `ui` can't draw color emoji on Linux (blood#2861). All are under the SIL Open Font
License; its texts go beside them.

window/widths.blood gets how wide Inter's letters are, so messages wrap without asking the toolkit.

lib/emoji.bin is one line per emoji ("EMOJI OFFSET LENGTH"), an empty line, then a zlib stream of
64x64 RGBA for each. Emoji are keyed without variation selectors, and without skin tones.

core/countries.blood gets the names of countries in English, from Unicode's CLDR (Unicode License v3).

lib/icon.argb is icon/palscape-blood.ico as X11 wants it: a width, a height and ARGB pixels per size.
96 is what KDE asks for; the .ico has no such size, so it comes from the largest.
"""
import json, os, sys, unicodedata, urllib.request, zlib
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from PIL import Image, ImageDraw, ImageFont

GH = "https://raw.githubusercontent.com"
FILES = {
    "NotoColorEmoji.ttf": f"{GH}/googlefonts/noto-emoji/v2.047/fonts/NotoColorEmoji.ttf",
    "OFL-noto-emoji.txt": f"{GH}/googlefonts/noto-emoji/v2.047/fonts/LICENSE",
    "emoji-test.txt": "https://unicode.org/Public/emoji/16.0/emoji-test.txt",
    "territories.json": f"{GH}/unicode-org/cldr-json/46.0.0/cldr-json/cldr-localenames-full/main/en/territories.json",
    "UNICODE-LICENSE.txt": f"{GH}/unicode-org/cldr-json/46.0.0/LICENSE",
    "Inter.ttf": f"{GH}/google/fonts/main/ofl/inter/Inter%5Bopsz,wght%5D.ttf",
    "Inter-Italic.ttf": f"{GH}/google/fonts/main/ofl/inter/Inter-Italic%5Bopsz,wght%5D.ttf",
    "OFL-inter.txt": f"{GH}/google/fonts/main/ofl/inter/OFL.txt",
    "Nunito.ttf": f"{GH}/google/fonts/main/ofl/nunito/Nunito%5Bwght%5D.ttf",
    "OFL-nunito.txt": f"{GH}/google/fonts/main/ofl/nunito/OFL.txt",
}
CUTS = [("Inter.ttf", "ui-regular", 400), ("Inter.ttf", "ui-medium", 500), ("Inter.ttf", "ui-semibold", 600),
        ("Inter.ttf", "ui-bold", 700), ("Inter-Italic.ttf", "ui-italic", 400),
        ("Inter-Italic.ttf", "ui-semibold-italic", 600), ("Nunito.ttf", "title", 900)]
SIDE = 64

cache, root = sys.argv[1], os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
lib = os.path.join(root, "lib")
os.makedirs(cache, exist_ok=True)
os.makedirs(os.path.join(lib, "fonts"), exist_ok=True)
for name, url in FILES.items():
    path = os.path.join(cache, name)
    if not os.path.exists(path):
        with urllib.request.urlopen(url) as r, open(path + ".part", "wb") as f:
            f.write(r.read())
        os.rename(path + ".part", path)
    if name.startswith("OFL"):
        with open(path, "rb") as r, open(os.path.join(lib, "fonts", name), "wb") as f:
            f.write(r.read())

tables = []
for source, name, weight in CUTS:
    font = TTFont(os.path.join(cache, source))
    axes = {a.axisTag for a in font["fvar"].axes}
    instantiateVariableFont(font, {"wght": weight, **({"opsz": 14} if "opsz" in axes else {})}, inplace=True)
    font.save(os.path.join(lib, "fonts", name + ".ttf"))
    if name in ("ui-regular", "ui-bold", "ui-italic"):
        cmap, em = font.getBestCmap(), font["head"].unitsPerEm
        wide = [round(font["hmtx"][cmap[c]][0] * 1000 / em) if c in cmap else 0 for c in range(0x20, 0x180)]
        rows = "\n".join("    " + ", ".join(map(str, wide[i:i + 16])) + "," for i in range(0, len(wide), 16))
        const = name[3:].upper()
        tables.append(f"/// {const.capitalize()}: thousandths of the text's size, from U+0020 to U+017F.\n"
                      f"pub const {const}_WIDTHS: [u32; {len(wide)}] = [\n{rows}\n]\n")
with open(os.path.join(root, "window", "widths.blood"), "w") as f:
    f.write("/// How far each letter of the window's font moves the pen. Written by tools/assets.py.\n"
            "namespace palscape.window\n\n" + "\n".join(tables))

for folder in (os.path.join(root, "core"), os.path.join(lib, "fonts")):
    with open(os.path.join(cache, "UNICODE-LICENSE.txt"), "rb") as i, open(os.path.join(folder, "UNICODE-LICENSE.txt"), "wb") as o:
        o.write(i.read())
# CLDR also names a few places and groups that aren't ISO 3166-1 countries.
names = json.load(open(os.path.join(cache, "territories.json"), encoding="utf-8"))["main"]["en"]["localeDisplayNames"]["territories"]
extra = {"AC", "CP", "CQ", "DG", "EA", "EU", "EZ", "IC", "QO", "TA", "UN", "XA", "XB", "XK", "ZZ"}
order = sorted((n, c) for c, n in names.items() if len(c) == 2 and c.isalpha() and c not in extra)
order.sort(key=lambda x: "".join(d for d in unicodedata.normalize("NFD", x[0]) if not unicodedata.combining(d)).casefold())
with open(os.path.join(root, "core", "countries.blood"), "w", encoding="utf-8") as f:
    f.write("/// ISO 3166-1 country codes with their English names, by name. Written by tools/assets.py.\n"
            f"namespace pal\n\npub const COUNTRIES: [(str, str); {len(order)}] = [\n"
            + "".join(f'    ("{c}", "{n}"),\n' for n, c in order) + "]\n")

glyphs = ImageFont.truetype(os.path.join(cache, "NotoColorEmoji.ttf"), 109, layout_engine=ImageFont.Layout.RAQM)
index, data, seen = [], bytearray(), set()
for line in open(os.path.join(cache, "emoji-test.txt"), encoding="utf-8"):
    if "; fully-qualified" not in line:
        continue
    codes = [int(c, 16) for c in line.split(";")[0].split()]
    if any(0x1F3FB <= c <= 0x1F3FF for c in codes):
        continue
    key = "".join(chr(c) for c in codes if c != 0xFE0F)
    text = "".join(map(chr, codes))
    if key in seen or glyphs.getlength(text) > 140:  # a sequence this font has no single picture for
        continue
    seen.add(key)
    im = Image.new("RGBA", (136, 136))
    ImageDraw.Draw(im).text((0, 0), text, font=glyphs, embedded_color=True)
    box = im.getbbox()
    if not box:
        continue
    side = max(box[2] - box[0], box[3] - box[1], 120)
    square = Image.new("RGBA", (side, side))
    square.paste(im.crop(box), ((side - box[2] + box[0]) // 2, (side - box[3] + box[1]) // 2))
    packed = zlib.compress(square.resize((SIDE, SIDE), Image.LANCZOS).tobytes(), 9)
    index.append(f"{key} {len(data)} {len(packed)}\n")
    data += packed
with open(os.path.join(lib, "emoji.bin"), "wb") as f:
    f.write("".join(index).encode() + b"\n" + data)
print(f"{len(index)} emoji, {len(data) / 1e6:.1f} MB")

ico = Image.open(os.path.join(root, "icon", "palscape-blood.ico"))
with open(os.path.join(lib, "icon.argb"), "wb") as f:
    for size in (16, 24, 32, 48, 64, 96):
        ico.size = (size, size) if size < 96 else (256, 256)
        px = ico.convert("RGBA").resize((size, size), Image.LANCZOS).tobytes()
        f.write(size.to_bytes(4, "little") * 2)
        f.write(b"".join(bytes((px[i + 2], px[i + 1], px[i], px[i + 3])) for i in range(0, len(px), 4)))

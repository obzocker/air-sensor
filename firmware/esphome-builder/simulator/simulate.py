# /// script
# requires-python = ">=3.11"
# dependencies = ["certifi", "pillow", "pyyaml", "ziglang"]
# ///
"""Renders the e-paper pages for a set of sensor readings to PNG files.

Compiles the real aqi_algo.h and display_renderer.h against esphome_mock.h, then draws the
recorded calls with the fonts, glyph sets and icons from air-quality-sensor.yaml.

    uv run simulator/simulate.py [--lang de|en] [--out DIR]
"""

import argparse
import re
import ssl
import subprocess
import sys
import urllib.request
from pathlib import Path

import certifi
import yaml
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
FIRMWARE = HERE.parent
CACHE = HERE / ".cache"
WIDTH, HEIGHT = 122, 250
NAN = float("nan")
MIN_GAP = 3
TLS = ssl.create_default_context(cafile=certifi.where())

# name, page (0 main, 1 detail), co2, pm1, pm2.5, pm4, pm10, voc, nox, temp, hum
SCENES = [
    ("excellent", 0, 520, 1.8, 3.1, 3.6, 3.9, 90, 1, 21.4, 45),
    ("good", 0, 700, 4.2, 8.0, 9.1, 9.8, 100, 1, 21.8, 47),
    ("moderate_co2", 0, 920, 2.0, 4.0, 4.5, 4.9, 110, 1, 22.6, 51),
    ("moderate_pm", 0, 560, 10.5, 18.4, 20.2, 21.0, 95, 1, 21.2, 44),
    ("moderate_voc_vent", 0, 560, 2.0, 4.0, 4.4, 4.8, 175, 1, 21.9, 49),
    ("fair_co2_vent", 0, 1180, 3.0, 6.0, 6.5, 7.0, 120, 1, 23.1, 55),
    ("moderate_pm_voc", 0, 600, 10.0, 18.0, 19.0, 20.0, 180, 1, 22.2, 48),
    ("fair_co2_pm", 0, 1250, 16.0, 28.4, 30.1, 31.0, 140, 2, 23.4, 58),
    ("poor_all_three", 0, 1650, 11.0, 19.2, 20.0, 21.3, 180, 3, 24.0, 62),
    ("poor_pm_high", 0, 480, 90.0, 152.4, 160.0, 171.0, 100, 1, 22.0, 50),
    ("poor_high_values", 0, 2450, 610.0, 999.0, 999.0, 999.0, 500, 250, 28.8, 95),
    ("limits_reached", 1, 800, 15.0, 15.0, 25.0, 45.0, 150, 20, 21.9, 49),
    ("below_limits", 1, 799, 14.9, 14.9, 24.9, 44.9, 149.4, 19, 21.9, 49),
    ("moderate_pm10", 0, 560, 4.0, 9.0, 20.0, 52.0, 95, 1, 21.2, 44),
    ("moderate_nox", 0, 560, 2.0, 4.0, 4.4, 4.8, 95, 35, 21.2, 44),
    ("fair_voc", 0, 560, 2.0, 4.0, 4.4, 4.8, 280, 1, 21.9, 49),
    ("hot_room", 0, 560, 2.0, 4.0, 4.4, 4.8, 100, 1, 40.4, 44),
    ("co2_extreme", 1, 12000, 9.6, 18.0, 19.0, 20.0, 120, 1, 26.0, 60),
    ("voc_warming_up", 0, 920, 9.6, 18.0, 19.0, 20.0, NAN, NAN, 21.0, 45),
    ("booting", 0, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN, NAN),
    ("detail_page", 1, 700, 4.2, 8.0, 9.1, 9.8, 100, 1, 21.8, 47),
]


class _IgnoreTags(yaml.SafeLoader):
    pass


_IgnoreTags.add_multi_constructor("!", lambda loader, suffix, node: None)


def load_device_config():
    return yaml.load((FIRMWARE / "air-quality-sensor.yaml").read_text(), Loader=_IgnoreTags)


def google_font(family: str, weight: int = 400) -> Path:
    path = CACHE / f"{family.replace('+', '_')}@{weight}.ttf"
    if not path.exists():
        css_url = f"https://fonts.googleapis.com/css2?family={family}:ital,wght@0,{weight}"
        css = urllib.request.urlopen(css_url, context=TLS).read().decode()
        ttf_url = re.search(r"url\((\S+?)\)", css).group(1)
        CACHE.mkdir(exist_ok=True)
        path.write_bytes(urllib.request.urlopen(ttf_url, context=TLS).read())
    return path


def font_file(file: str) -> Path:
    if not file.startswith("gfonts://"):
        return FIRMWARE / file
    family, _, weight = file.removeprefix("gfonts://").partition("@")
    return google_font(family, int(weight or 400))


def load_fonts(config):
    fonts = {}
    for entry in config["font"]:
        font = ImageFont.truetype(str(font_file(entry["file"])), entry["size"])
        fonts[entry["id"]] = (font, set(entry.get("glyphs", [])))
    return fonts


def load_images(config):
    images = {}
    for entry in config["image"]:
        image = Image.open(FIRMWARE / entry["file"]).convert("RGBA")
        if "resize" in entry:
            image.thumbnail(tuple(int(v) for v in entry["resize"].split("x")))
        # ESPHome uses the alpha channel of alpha-only icons as the binary image.
        images[entry["id"]] = image.getchannel("A").point(lambda a: 255 if a >= 128 else 0, "1")
    return images


def build(lang: str) -> Path:
    binary = CACHE / f"sim_{lang}"
    CACHE.mkdir(exist_ok=True)
    subprocess.run(
        [sys.executable, "-m", "ziglang", "c++", "-std=c++20", "-O1",
         "-include", str(FIRMWARE / "air-quality-sensor" / f"lang_{lang}.h"),
         str(HERE / "sim.cpp"), "-o", str(binary)],
        check=True,
    )
    return binary


def anchor(align: int) -> str:
    horizontal = {0x00: "l", 0x08: "m", 0x10: "r"}[align & 0x18]
    vertical = {0x00: "a", 0x01: "m", 0x02: "s", 0x04: "d"}[align & 0x07]
    return horizontal + vertical


def render(ops, fonts, images, scene):
    canvas = Image.new("1", (WIDTH, HEIGHT), 1)
    draw = ImageDraw.Draw(canvas)
    draw.fontmode = "1"
    text_boxes = []
    for op in ops:
        kind, args = op[0], op[1:]
        if kind == "fill":
            draw.rectangle([0, 0, WIDTH, HEIGHT], fill=1 - int(args[0]))
        elif kind == "line":
            x1, y1, x2, y2, ink = map(int, args)
            draw.line([x1, y1, x2, y2], fill=1 - ink)
        elif kind == "text":
            x, y, font_id, ink, align, text = int(args[0]), int(args[1]), args[2], int(args[3]), int(args[4]), args[5]
            font, glyphs = fonts[font_id]
            missing = {c for c in text if c not in glyphs}
            if missing:
                print(f"  {scene}: glyphs {''.join(sorted(missing))!r} missing from font {font_id}")
            draw.text((x, y), text, font=font, fill=1 - ink, anchor=anchor(align))
            box = draw.textbbox((x, y), text, font=font, anchor=anchor(align))
            if box[0] < 0 or box[2] > WIDTH:
                print(f"  {scene}: {text!r} runs off the display ({box[0]}..{box[2]})")
            for other, other_box in text_boxes:
                same_line = box[1] < other_box[3] and other_box[1] < box[3]
                if same_line and box[0] < other_box[2] + MIN_GAP and other_box[0] < box[2] + MIN_GAP:
                    print(f"  {scene}: {text!r} is closer than {MIN_GAP} px to {other!r}")
            text_boxes.append((text, box))
        elif kind == "image":
            x, y, image_id, align, ink_on, ink_off = int(args[0]), int(args[1]), args[2], *map(int, args[3:])
            mask = images[image_id]
            w, h = mask.size
            x -= {0x00: 0, 0x04: w // 2, 0x08: w}[align & 0x0C]
            y -= {0x00: 0, 0x01: h // 2, 0x02: h}[align & 0x03]
            canvas.paste(1 - ink_off, (x, y, x + w, y + h))
            canvas.paste(1 - ink_on, (x, y), mask)
    return canvas


def overview(pages, path: Path, scale=2, columns=6):
    caption_h, pad = 44, 12
    cell_w, cell_h = WIDTH * scale + 2 * pad, HEIGHT * scale + caption_h + 2 * pad
    rows = (len(pages) + columns - 1) // columns
    sheet = Image.new("RGB", (cell_w * min(columns, len(pages)), cell_h * rows), (225, 225, 220))
    draw = ImageDraw.Draw(sheet)
    caption = ImageFont.truetype(str(google_font("Montserrat")), 12)
    for i, (name, info, page) in enumerate(pages):
        x, y = (i % columns) * cell_w + pad, (i // columns) * cell_h + pad
        draw.rectangle([x - 2, y - 2, x + WIDTH * scale + 1, y + HEIGHT * scale + 1], fill=(60, 60, 60))
        sheet.paste(page.resize((WIDTH * scale, HEIGHT * scale), Image.NEAREST).convert("RGB"), (x, y))
        draw.text((x, y + HEIGHT * scale + 6), name, font=caption, fill=(0, 0, 0))
        draw.text((x, y + HEIGHT * scale + 22), info, font=caption, fill=(90, 90, 90))
    sheet.save(path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--lang", choices=["de", "en"], action="append")
    parser.add_argument("--out", type=Path, default=HERE / "out")
    args = parser.parse_args()

    config = load_device_config()
    fonts, images = load_fonts(config), load_images(config)
    stdin = "".join(" ".join(str(v) for v in scene) + "\n" for scene in SCENES)
    for lang in args.lang or ["de", "en"]:
        output = subprocess.run([build(lang)], input=stdin, capture_output=True, text=True, check=True).stdout
        scenes = []
        for line in output.splitlines():
            op = line.split("\t")
            if op[0] == "scene":
                scenes.append((op[1], op[2:], []))
            else:
                scenes[-1][2].append(op)

        out_dir = args.out / lang
        out_dir.mkdir(parents=True, exist_ok=True)
        pages = []
        for name, (status, action, reason), ops in scenes:
            page = render(ops, fonts, images, f"{lang}/{name}")
            page.resize((WIDTH * 3, HEIGHT * 3), Image.NEAREST).save(out_dir / f"{name}.png")
            pages.append((name, f"{status} | {action}", page))
            print(f"{lang}/{name}: {status} | {action} | {reason}")
        overview(pages, args.out / f"overview_{lang}.png")
    print(f"Written to {args.out}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Build the bundled NanoELS Nextion-emulation reference skins.

The generated pages preserve controller-facing names and touch tags. Native
openHASP widget IDs, visual properties and geometry may vary per skin.
"""
from __future__ import annotations

import argparse
from copy import deepcopy
import json
import shutil
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BASE_PAGES = ROOT / "panel-files" / "pages.jsonl"
ASSETS = ("icons.png", "mono.ttf", "mono16.bin", "mono24.bin", "mono32.bin", "mono40.bin", "mono48.bin", "mono56.bin")
SKINS = ROOT / "skins"

Y_AXIS_IDS = {15, 16, 17, 18, 38, 39, 120, 121}

PREVIEW_VALUES = {
    "t3": "READY - JOG MODE",
    "bStatus": "RUN",
    "bMode": "THREAD",
    "tPitch": "1.250 MM",
    "bMeasure": "MM",
    "tStepVal": "0.050",
    "tRPMVal": "850 RPM",
    "tTurnsVal": "12.4",
    "tAngleVal": "245 DEG",
    "tX": "-0.125",
    "tZ": "12.450",
    "tXUp": "+1.000",
    "tXDown": "-1.000",
    "tZLeft": "0.000",
    "tZRight": "25.000",
    "bX": "X",
    "bZ": "Z",
    "mStop": "STOP",
    "mBack": "BACK",
    "mPlay": "START",
    "mPlus": "+",
    "mMinus": "-",
    "m0": "UP",
    "m1": "DOWN",
    "m2": "FWD",
    "m5": "BACK",
    "m6": "LEFT",
    "m7": "RIGHT",
}

PIXEL_FONT = {
    " ": ("000", "000", "000", "000", "000", "000", "000"),
    "-": ("00000", "00000", "00000", "11111", "00000", "00000", "00000"),
    ".": ("000", "000", "000", "000", "000", "110", "110"),
    "+": ("00000", "00100", "00100", "11111", "00100", "00100", "00000"),
    "/": ("00001", "00010", "00100", "01000", "10000", "00000", "00000"),
    "0": ("01110", "10001", "10011", "10101", "11001", "10001", "01110"),
    "1": ("00100", "01100", "00100", "00100", "00100", "00100", "01110"),
    "2": ("01110", "10001", "00001", "00010", "00100", "01000", "11111"),
    "3": ("11110", "00001", "00001", "01110", "00001", "00001", "11110"),
    "4": ("00010", "00110", "01010", "10010", "11111", "00010", "00010"),
    "5": ("11111", "10000", "10000", "11110", "00001", "00001", "11110"),
    "6": ("00110", "01000", "10000", "11110", "10001", "10001", "01110"),
    "7": ("11111", "00001", "00010", "00100", "01000", "01000", "01000"),
    "8": ("01110", "10001", "10001", "01110", "10001", "10001", "01110"),
    "9": ("01110", "10001", "10001", "01111", "00001", "00010", "11100"),
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "C": ("01110", "10001", "10000", "10000", "10000", "10001", "01110"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "F": ("11111", "10000", "10000", "11110", "10000", "10000", "10000"),
    "G": ("01110", "10001", "10000", "10111", "10001", "10001", "01110"),
    "H": ("10001", "10001", "10001", "11111", "10001", "10001", "10001"),
    "I": ("01110", "00100", "00100", "00100", "00100", "00100", "01110"),
    "J": ("00001", "00001", "00001", "00001", "10001", "10001", "01110"),
    "K": ("10001", "10010", "10100", "11000", "10100", "10010", "10001"),
    "L": ("10000", "10000", "10000", "10000", "10000", "10000", "11111"),
    "M": ("10001", "11011", "10101", "10101", "10001", "10001", "10001"),
    "N": ("10001", "11001", "10101", "10011", "10001", "10001", "10001"),
    "O": ("01110", "10001", "10001", "10001", "10001", "10001", "01110"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    "Q": ("01110", "10001", "10001", "10001", "10101", "10010", "01101"),
    "R": ("11110", "10001", "10001", "11110", "10100", "10010", "10001"),
    "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
    "T": ("11111", "00100", "00100", "00100", "00100", "00100", "00100"),
    "U": ("10001", "10001", "10001", "10001", "10001", "10001", "01110"),
    "V": ("10001", "10001", "10001", "10001", "10001", "01010", "00100"),
    "W": ("10001", "10001", "10001", "10101", "10101", "10101", "01010"),
    "X": ("10001", "10001", "01010", "00100", "01010", "10001", "10001"),
    "Y": ("10001", "10001", "01010", "00100", "00100", "00100", "00100"),
    "Z": ("11111", "00001", "00010", "00100", "01000", "10000", "11111"),
}


def records():
    return [json.loads(line) for line in BASE_PAGES.read_text().splitlines() if line.strip()]


def object_by_id(items, object_id):
    return next(item for item in items if item.get("page") == 1 and item.get("id") == object_id)


def place(item, x, y, w, h):
    item.update(x=x, y=y, w=w, h=h)


def style(item, bg, text="#FFFFFF", pressed="#35505A"):
    if item.get("obj") == "btn":
        item.update(bg_color=bg, text_color=text, bg_color02=pressed, text_color02="#FFFFFF")


def set_font(item, font):
    if item.get("obj") in {"btn", "label"}:
        item["text_font"] = font


def hide_y_axis(items):
    return [item for item in items if not (item.get("page") == 1 and item.get("id") in Y_AXIS_IDS)]


def recolor_mode_menu(items, accent):
    for item in items:
        if item.get("page") != 2:
            continue
        if item.get("obj") == "btn":
            style(item, "#102128", "#EAF6F8", "#1D5664")
            item["border_width"] = 1
            item["border_color"] = accent
        if item.get("obj") == "label":
            item["text_color"] = accent
        if item.get("obj") == "img":
            item["image_recolor"] = accent


def default(items):
    """Unmodified NanoELS H5 reference layout."""
    return items


def write_preview(directory, items):
    """Create a PNG visual index for a skin bundle."""
    page = next(item for item in items if item.get("page") == 1 and item.get("id") == 0)
    width, height = 800, 480

    def color(value):
        value = value.lstrip("#")
        if len(value) != 6:
            return (0, 0, 0)
        return tuple(int(value[offset:offset + 2], 16) for offset in (0, 2, 4))

    pixels = bytearray(color(page.get("bg_color", "#000000")) * width * height)

    def fill_rect(x0, y0, x1, y1, fill):
        x0, x1 = max(0, x0), min(width, x1)
        y0, y1 = max(0, y0), min(height, y1)
        row = bytes(fill) * max(0, x1 - x0)
        for row_index in range(y0, y1):
            start = (row_index * width + x0) * 3
            pixels[start:start + len(row)] = row

    def draw_text(value, x, y, item_width, item_height, fill, align):
        value = value.upper()
        glyphs = [PIXEL_FONT.get(char, PIXEL_FONT[" "]) for char in value]
        units = sum(len(glyph[0]) + 1 for glyph in glyphs) - 1
        if units <= 0:
            return
        scale = max(1, min(item_height // 10, max(1, (item_width - 12) // units)))
        text_width = units * scale
        left = x + (8 if align == "left" else item_width - text_width - 8 if align == "right" else (item_width - text_width) // 2)
        top = y + max(2, (item_height - 7 * scale) // 2)
        cursor = left
        for glyph in glyphs:
            for row_index, row in enumerate(glyph):
                for column_index, bit in enumerate(row):
                    if bit == "1":
                        fill_rect(cursor + column_index * scale, top + row_index * scale,
                                  cursor + (column_index + 1) * scale, top + (row_index + 1) * scale, fill)
            cursor += (len(glyph[0]) + 1) * scale

    for item in items:
        if item.get("page") != 1 or item.get("hidden") or item.get("obj") not in {"btn", "label"}:
            continue
        x, y, item_width, item_height = (item.get(key, 0) for key in ("x", "y", "w", "h"))
        if not item_width or not item_height:
            continue
        x0, x1 = max(0, x), min(width, x + item_width)
        y0, y1 = max(0, y), min(height, y + item_height)
        fill_rect(x0, y0, x1, y1, color(item.get("bg_color", "#000000")))
        text = PREVIEW_VALUES.get(item.get("comment"), item.get("text", ""))
        if text:
            draw_text(text, x, y, item_width, item_height, color(item.get("text_color", "#FFFFFF")), item.get("align", "center"))
    source = directory / ".preview-source.ppm"
    source.write_bytes(f"P6\n{width} {height}\n255\n".encode() + pixels)
    try:
        result = subprocess.run(
            ["sips", "-s", "format", "png", str(source), "--out", str(directory / "preview.png")],
            check=False,
            capture_output=True,
            text=True,
        )
        if result.returncode:
            raise RuntimeError(f"Could not create preview.png: {result.stderr.strip()}")
    finally:
        source.unlink(missing_ok=True)


def classic(items):
    """Recreate GeckoSub collection #1 at its native 800 by 480 size."""
    from classic_layout import build_classic

    return build_classic(items)


def modern_teal(items):
    """Recreate collection #3, including named future-feature controls."""
    from modern_layout import build_modern

    return build_modern(items)


def skin_records(transform):
    source = records()
    items = transform(source)
    if transform is default:
        return items
    speed = next(item for item in items if item.get("comment") == "tRPMVal")
    speed.pop("text_color02", None)
    next_id = max(item["id"] for item in items if item.get("page") == 1) + 1
    for name in ("tSpeedNormal", "tSpeedPreview"):
        palette = deepcopy(next(item for item in source if item.get("comment") == name))
        palette["id"] = next_id
        if name == "tSpeedNormal":
            palette["text_color"] = speed["text_color"]
        items.append(palette)
        next_id += 1
    return items


def write_skin(name, title, source, transform, omits_y_axis=True):
    directory = SKINS / name
    directory.mkdir(parents=True, exist_ok=True)
    items = skin_records(transform)
    if transform is default:
        shutil.copy2(BASE_PAGES, directory / "pages.jsonl")
    else:
        (directory / "pages.jsonl").write_text("\n".join(json.dumps(item, separators=(",", ":")) for item in items) + "\n")
    # Preserve approved panel captures, including the default skin.
    if name == "nanoels-h5-default" and not (directory / "preview.png").exists():
        write_preview(directory, items)
    for asset in ASSETS:
        shutil.copy2(ROOT / "panel-files" / asset, directory / asset)
    if name == "classic-large-readout":
        from classic_layout import prepare_fonts, write_assets

        write_assets(ROOT, directory)
        prepare_fonts(ROOT, directory)
    elif name == "modern-teal":
        from classic_layout import prepare_fonts
        from modern_layout import write_assets

        write_assets(ROOT, directory)
        prepare_fonts(ROOT, directory)
    (directory / "README.md").write_text(
        f"# {title}\n\n"
        f"800 × 480 openHASP skin inspired by {source}. It uses the Nextion-emulation UART contract."
        + (" It omits optional Y-axis controls." if omits_y_axis else "")
        + "\n\n"
        "Upload every file in this directory to the panel filesystem root, select `/pages.jsonl` as the startup layout, and restart the panel.\n"
        "\nRequested speeds use light purple for 1.5 seconds. The hidden `tSpeedPreview` and `tSpeedNormal` labels define this skin's preview and normal speed colours through standard Nextion `.pco` references.\n"
    )
    if name == "classic-large-readout":
        with (directory / "README.md").open("a") as description:
            description.write(
                "\nDSEG7 Classic Bold is used at 72 px for X/Z, 28 px for speed (including mode suffixes), and 16 px for limits. "
                "Lexend Regular uses separate sizes for labels, status, units, run/stop and the 70 px number keys. "
                "The pitch uses 16 px monospace text in a widened field for aligned thread names and one-digit starts. "
                "The bitmap fonts have 8-bit antialiased coverage.\n\n"
                "The bottom number row, four-way X/Z jog cluster, amber pitch controls and vertical stop/run "
                "buttons follow collection #1. The gray X / dia button applies a pending keypad diameter "
                "or enables/disables X when no number is entered. Y, spindle turns/angle and the original firmware-only "
                "long-press functions are omitted. The existing mode page remains available.\n\n"
                "The preview.png is a capture from the panel and is preserved during regeneration.\n"
            )
    elif name == "modern-teal":
        with (directory / "README.md").open("a") as description:
            description.write(
                "\nThis rebuild follows collection #3's header groups, X/Z limit controls, middle jog column, "
                "right-hand keypad and bottom start/stop strip. Rajdhani Bold/Medium provide separate sizes "
                "for coordinates, keycaps, limits and labels, with Lexend for the small footer. "
                "Font identification is a visual match to the preview; all generated fonts use 8-bit antialiased coverage.\n\n"
                "The widened pitch readout uses 16 px monospace text for aligned thread names and one-digit starts.\n\n"
                "### Future NanoELS controls\n\n"
                "The following momentary controls transmit Nextion page 0 press/release events. "
                "Their IDs are reserved by this skin and unused in the current H5 key table. "
                "They do not perform local machining logic or change controller state.\n\n"
                "| Name | Nextion component ID | Intended future action |\n"
                "| --- | --- | --- |\n"
                "| `bAbsolute` | 202 | Request absolute coordinates |\n"
                "| `bIncremental` | 203 | Request incremental coordinates |\n"
                "| `bMisc` | 204 | Request the future miscellaneous workflow |\n"
                "| `bReset` | 205 | Request the future reset workflow; semantics remain to be defined |\n\n"
                "`bDiameter` sends Nextion page 0 / component 200 to select the retained-diameter X readout. "
                "Type the known diameter first, then tap dia to apply it and select that view. "
                "`bRadius` sends component 201 and shows half the retained diameter on X. "
                "The speed field uses live `tRPMVal` updates and page 0 / component 8 to cycle modes "
                "or apply keypad speed entry. `tStepUnit` receives the current increment units from NanoELS. "
                "These fields require the matching `local/ui` firmware update. X zeroing or coordinate entry "
                "returns to the coordinate view, which is also the controller's startup view.\n\n"
                "The abs highlight reproduces the reference's default appearance and awaits controller state handling. "
                "Existing axis, limit, jog, pitch, keypad and start/stop touch identities remain intact.\n\n"
                "The preview.png is a capture from the panel and is preserved during regeneration.\n"
            )
    else:
        with (directory / "README.md").open("a") as description:
            description.write(
                "\nThe pages.jsonl is an exact copy of the current panel-files/pages.jsonl reference layout. "
                "Pitch, speed and status use 32 px text, and units use 40 px text.\n"
            )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--skin", choices=("nanoels-h5-default", "classic-large-readout", "modern-teal"))
    args = parser.parse_args()
    if args.skin in (None, "nanoels-h5-default"):
        write_skin(
            "nanoels-h5-default", "NanoELS H5 default",
            "the current NanoELS H5 reference layout", default, omits_y_axis=False,
        )
    if args.skin in (None, "classic-large-readout"):
        write_skin(
            "classic-large-readout", "Classic large-readout",
            "collection #1, GeckoSub’s classic Nextion screenset", classic,
        )
    if args.skin in (None, "modern-teal"):
        write_skin(
            "modern-teal", "Modern teal",
            "collection #3, GeckoSub’s teal LVGL redesign preview", modern_teal,
        )


if __name__ == "__main__":
    main()

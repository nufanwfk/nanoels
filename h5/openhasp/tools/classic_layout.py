"""GeckoSub classic reference layout, fonts and antialiased arrow assets."""

from copy import deepcopy
import importlib.util
import shutil


def build_classic(source):
    originals = {item.get("comment"): item for item in source if item.get("page") == 1}
    items = [{"page": 1, "id": 0, "bg_color": "#000000", "prev": 1, "next": 1, "back": 1}]
    decorative_id = 100

    def control(name, box, font, background="#000000", text="--", align="center", radius=0):
        item = deepcopy(originals[name])
        item.update(x=box[0], y=box[1], w=box[2], h=box[3], text=text,
                    text_font=font, text_color="#FFFFFF", bg_color=background,
                    bg_opa=255, border_width=0, radius=radius, pad_top=0,
                    pad_bottom=0, pad_left=0, pad_right=0, align=align, mode="crop")
        if item["obj"] == "btn":
            item.update(click=True, toggle=False, bg_color02="#505050", text_color02="#FFFFFF")
        items.append(item)
        return item

    def decoration(box, text="", font="lexend18", background="#000000", **properties):
        nonlocal decorative_id
        item = dict(page=1, id=decorative_id, obj="label", x=box[0], y=box[1],
                    w=box[2], h=box[3], text=text, text_font=font, text_color="#FFFFFF",
                    bg_color=background, bg_opa=255, border_width=0, radius=0,
                    pad_top=0, pad_bottom=0, pad_left=0, pad_right=0, align="center", click=False)
        decorative_id += 1
        item.update(properties)
        items.append(item)
        return item

    def arrow(box, filename):
        nonlocal decorative_id
        items.append(dict(page=1, id=decorative_id, obj="img", x=box[0], y=box[1],
                          w=box[2], h=box[3], auto_size=0, src=f"L:/{filename}", click=False))
        decorative_id += 1

    # Keep the original font hierarchy. The current H5 emits three decimals,
    # so 72 px coordinates and 16 px limits fit its eight-character fields.
    control("tX", (8, 4, 416, 110), "dseg72", align="right")
    control("tZ", (8, 126, 416, 110), "dseg72", align="right")
    control("bX", (10, 10, 24, 28), "lexend18", text="X")
    control("bZ", (10, 132, 24, 28), "lexend18", text="Z")
    decoration((10, 258, 48, 24), "Speed", "lexend16", align="left")
    control("tRPMVal", (45, 285, 208, 70), "dseg28", align="left")
    decoration((144, 369, 111, 18), "NanoELS H5", "lexend14")

    decoration((441, 11, 349, 91), background="#303030", radius=3)
    control("bStatus", (447, 17, 76, 40), "lexend31", "#303030")
    control("bMode", (524, 17, 156, 40), "lexend31", "#303030")
    control("tPitch", (686, 17, 96, 40), "lexend12", "#303030", align="right")
    decoration((455, 61, 322, 1), background="#B0B0B0")
    control("t3", (447, 68, 336, 27), "lexend14", "#303030", text="Waiting for NanoELS")

    control("mPlus", (441, 113, 80, 60), "lexend44", "#E99A00", text="+", radius=3)
    control("mMinus", (441, 183, 80, 60), "lexend44", "#E99A00", text="-", radius=3)
    for name, x, y, direction in (
        ("tXUp", 531, 113, "up"), ("tXDown", 621, 113, "down"),
        ("tZLeft", 531, 183, "left"), ("tZRight", 621, 183, "right"),
    ):
        # A button's internal label remains vertically centered despite the
        # padding setting. Use independent geometry for the numeric readout.
        surface = decoration((x, y, 80, 60), background="#8B0000", radius=3)
        surface.update(obj="btn", click=True, toggle=False, bg_grad_dir=0,
                       bg_color02="#505050", tag=deepcopy(originals[name]["tag"]))
        control(name, (x, y + 34, 80, 24), "dseg16", "#8B0000")
        arrow((x + 8, y + 3, 64, 26), f"classic-limit-{direction}.png")

    control("mStop", (711, 113, 80, 130), "lexend23", "#FF0000", text="stop", radius=3)
    control("mPlay", (711, 255, 80, 130), "lexend23", "#55CC00", text="run", radius=3)

    # local/ui uses X enable to apply a pending keypad diameter. With no
    # number entered, the button retains its axis-enable action.
    axis = decoration((261, 255, 80, 60), "X /\ndia", "lexend21", "#969696", radius=3)
    axis.update(obj="btn", click=True, toggle=False, bg_grad_dir=0, bg_grad_dir02=0,
                bg_color02="#505050",
                tag={"nextion_page": 0, "nextion_id": 11})
    control("bMeasure", (261, 325, 80, 60), "lexend16", "#969696", radius=3)
    step = control("tStepVal", (351, 255, 80, 130), "lexend16", "#00AAA9", radius=3)
    step["pad_top"] = 42
    decoration((355, 271, 72, 28), "incr", "lexend22", "#00AAA9")

    for name, x, y, direction in (
        ("m6", 441, 291, "left"), ("m0", 531, 255, "up"),
        ("m1", 531, 325, "down"), ("m7", 621, 291, "right"),
    ):
        control(name, (x, y, 80, 60), "lexend25", "#00AAA9", text="", radius=3)
        arrow((x + 8, y + 2, 64, 56), f"classic-jog-{direction}.png")

    for index, digit in enumerate("1234567890"):
        control(f"bD{digit}", (11 + 80 * index, 397, 69, 75), "lexend70", "#303030", text=digit, radius=2)

    # Retain the existing controller-owned mode page and its exact touch tags.
    for original in source:
        if original.get("page") == 2:
            item = deepcopy(original)
            if "text_font" in item:
                item["text_font"] = "lexend25"
            items.append(item)
    return items


def write_assets(root, directory):
    """Write the actual panel icons; previews are intentionally untouched."""
    from PIL import Image, ImageDraw

    for filename in ("dseg.ttf", "lexend.ttf", "LICENSE-DSEG.txt", "LICENSE-Lexend.txt"):
        shutil.copy2(root / "font-sources" / "classic" / filename, directory / filename)
    for kind, size in (("jog", (64, 56)), ("limit", (64, 26))):
        for direction in ("up", "down", "left", "right"):
            scale = 4
            if kind == "limit":
                # Keep a square glyph while rotating; add transparent margins
                # to fit the wide image widget instead of stretching it.
                canvas = Image.new("RGBA", (24 * scale, 24 * scale))
                draw = ImageDraw.Draw(canvas)
                points = [(12, 4), (6, 10), (10, 10), (10, 22), (14, 22), (14, 10), (18, 10)]
                draw.rectangle((6 * scale, scale, 18 * scale, 2 * scale), fill="white")
            else:
                canvas = Image.new("RGBA", (64 * scale, 64 * scale))
                draw = ImageDraw.Draw(canvas)
                points = [(32, 8), (12, 28), (27, 28), (27, 56), (37, 56), (37, 28), (52, 28)]
            draw.polygon([(x * scale, y * scale) for x, y in points], fill="white")
            rotation = {"up": 0, "left": 90, "down": 180, "right": 270}[direction]
            canvas = canvas.rotate(rotation)
            if kind == "limit":
                frame = Image.new("RGBA", (size[0] * scale, size[1] * scale))
                frame.alpha_composite(canvas, (20 * scale, scale))
                canvas = frame
            canvas.resize(size, Image.Resampling.LANCZOS).save(directory / f"classic-{kind}-{direction}.png")


def prepare_fonts(root, directory):
    """Use the branch's converter/metrics with DSEG's supported glyph range."""
    tool_path = root.parents[2] / "openHASP" / "tools" / "prepare_skin.py"
    spec = importlib.util.spec_from_file_location("openhasp_prepare_skin", tool_path)
    tool = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(tool)
    fonts, characters = tool.discover(directory)
    converter = tool.font_converter()
    text_range = ",".join(hex(ord(char)) for char in sorted(characters))
    for reference, source, size, binary in fonts:
        # The converter rejects unsupported ranges instead of skipping them.
        ranges = "0x20,0x2d-0x2e,0x30-0x39" if reference.startswith("dseg") else text_range
        font_converter = converter
        if reference == "dseg28":
            # Keep the speed readout in DSEG, adding its C/F/M glyphs. DSEG
            # lacks the requested-value marker and PWM percent symbol.
            ranges += ",0x43,0x46,0x4d"
            font_converter = converter + ["--font", str(directory / "lexend.ttf"),
                                          "--range", "0x25,0x3e", "--autohint-off"]
        print(f"Generating {reference}.bin", flush=True)
        tool.convert_font(font_converter, source, size, binary, ranges)

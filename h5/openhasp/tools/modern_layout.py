"""Collection #3's teal/amber dashboard adapted to the NanoELS UART contract."""

from copy import deepcopy
import shutil


PANEL = "#182429"
HEADER = "#203039"
KEY = "#394852"
TEAL = "#087D8B"
AMBER = "#DE9531"
AQUA = "#4AD2CD"
BORDER = "#5A656A"


def build_modern(source):
    originals = {item.get("comment"): item for item in source if item.get("page") == 1}
    items = [{"page": 1, "id": 0, "bg_color": "#000000", "prev": 1, "next": 1, "back": 1}]
    next_id = 100

    def element(box, text="", font="rajtext22", background=PANEL, obj="label", **properties):
        nonlocal next_id
        item = dict(page=1, id=next_id, obj=obj, x=box[0], y=box[1], w=box[2], h=box[3],
                    text=text, text_font=font, text_color="#F5F7F7", bg_color=background,
                    bg_opa=255, bg_grad_dir=0, bg_grad_dir02=0, border_width=1,
                    border_color=BORDER, radius=2, shadow_width=0, pad_top=0,
                    pad_bottom=0, pad_left=0, pad_right=0, align="center", mode="crop", click=False)
        next_id += 1
        if obj == "btn":
            item.update(click=True, toggle=False, bg_color02="#52646C", text_color02="#FFFFFF")
        item.update(properties)
        items.append(item)
        return item

    def control(name, box, font, background=PANEL, text="--", obj=None, **properties):
        item = element(box, text, font, background, obj or originals[name]["obj"], **properties)
        item["id"] = originals[name]["id"]
        item["comment"] = name
        if "tag" in originals[name]:
            item["tag"] = deepcopy(originals[name]["tag"])
        return item

    def alias(box, identity, text="", font="rajtext22", background=HEADER, **properties):
        return element(box, text, font, background, "btn",
                       tag={"nextion_page": 0, "nextion_id": identity}, **properties)

    def image(box, filename):
        nonlocal next_id
        items.append(dict(page=1, id=next_id, obj="img", x=box[0], y=box[1],
                          w=box[2], h=box[3], src=f"L:/{filename}", auto_size=0, click=False))
        next_id += 1

    # New controls retain the reference's captions. IDs 200--205 are reserved
    # for future NanoELS support; there is no local machining/state logic.
    control("bMode", (5, 5, 144, 59), "rajdhani32", TEAL)
    element((155, 5, 113, 59), background=HEADER)
    diameter = alias((156, 6, 55, 57), 200, "dia", "rajdhani28", border_width=0, text_color="#10AD39")
    diameter["comment"] = "bDiameter"
    radius = alias((212, 6, 55, 57), 201, "rad", "rajtext24", border_width=0, text_color="#9A9E9F")
    radius["comment"] = "bRadius"
    element((211, 20, 1, 29), background=BORDER, border_width=0)
    element((275, 5, 113, 59), background=HEADER)
    absolute = alias((276, 6, 55, 57), 202, "abs", "rajdhani28", border_width=0, text_color="#10AD39")
    absolute["comment"] = "bAbsolute"
    incremental = alias((332, 6, 55, 57), 203, "inc", "rajtext24", border_width=0, text_color="#9A9E9F")
    incremental["comment"] = "bIncremental"
    element((331, 20, 1, 29), background=BORDER, border_width=0)
    control("bMeasure", (395, 5, 52, 59), "rajdhani22", HEADER)
    alias((452, 5, 52, 59), 5)
    image((462, 18, 32, 32), "modern-reverse.png")
    misc = alias((510, 5, 52, 59), 204, "misc", "rajtext22")
    misc["comment"] = "bMisc"
    element((569, 5, 226, 59), background=HEADER)
    element((580, 19, 65, 28), "pitch", "rajtext24", HEADER, border_width=0, align="left")
    control("tPitch", (695, 14, 92, 41), "rajdhani38", "#ECEEEE", text_color="#091410", border_width=0)

    # Large X/Z coordinates and separate limit fields/icons. Font size 80
    # fits NanoELS's padded three-decimal values inside this reference layout.
    element((5, 70, 383, 311))
    control("tX", (45, 72, 329, 75), "rajdhani80", border_width=0, align="right")
    control("bX", (17, 81, 27, 30), "rajdhani32", TEAL, text="X")
    control("tZ", (45, 196, 329, 75), "rajdhani80", border_width=0, align="right")
    control("bZ", (17, 208, 27, 30), "rajdhani32", AMBER, text="Z")
    for value_name, button_name, x, y, letter, direction, color in (
        ("tXUp", "mXUp", 66, 157, "X", "up", TEAL),
        ("tXDown", "mXDown", 258, 157, "X", "down", TEAL),
        ("tZLeft", "m3", 66, 280, "Z", "left", AMBER),
        ("tZRight", "m4", 258, 280, "Z", "right", AMBER),
    ):
        # Keep the clickable frame separate from the text. Button labels use
        # the full button width, so padding alone does not inset their text.
        identity = originals[value_name]["tag"]["nextion_id"]
        alias((x - 12, y, 85, 26), identity, background=PANEL)
        readout = control(value_name, (x - 6, y, 73, 26), "rajdhani20",
                          obj="label", align="right", border_width=0, bg_opa=0)
        readout.pop("tag", None)
        button = control(button_name, (x + 77, y, 40, 26), "rajdhani24", color,
                         text=letter, align="left")
        button["pad_left"] = 4
        image((x + 99, y + 5, 16, 16), f"modern-limit-{direction}.png")
    element((17, 195, 357, 1), background=BORDER, border_width=0)
    element((17, 317, 357, 1), background=BORDER, border_width=0)
    # This named field accepts future controller updates; the demo supplies
    # a representative value, rather than mislabelling RPM as surface speed.
    element((17, 329, 243, 46))
    element((24, 335, 145, 30), "Surface Speed", "rajtext22", border_width=0, align="left")
    speed = element((174, 324, 78, 46), "--", "rajdhani48", border_width=0,
                    align="right", bg_opa=0)
    speed["comment"] = "tSurfaceSpeed"
    reset = alias((267, 329, 108, 46), 205, "reset", "rajtext30", KEY)
    reset["comment"] = "bReset"

    # Middle column: increment, X jog, Z jog, pitch +/-.
    element((395, 70, 167, 311))
    alias((402, 77, 152, 69), 7, background=KEY)
    element((445, 80, 66, 18), "incr", "rajtext16", KEY, border_width=0)
    image((405, 103, 22, 22), "modern-step.png")
    control("tStepVal", (428, 96, 100, 43), "rajdhani36", KEY, border_width=0)
    unit = element((530, 111, 22, 19), "--", "rajtext14", KEY, border_width=0)
    unit["comment"] = "tStepUnit"
    for name, x, y, direction, color in (
        ("m0", 402, 153, "up", TEAL), ("m1", 482, 153, "down", TEAL),
        ("m6", 402, 229, "left", AMBER), ("m7", 482, 229, "right", AMBER),
    ):
        control(name, (x, y, 72, 69), "rajdhani32", color, text="")
        image((x + 16, y + 14, 40, 40), f"modern-jog-{direction}.png")
    control("mPlus", (402, 305, 72, 70), "rajdhani52", AQUA, text="+")
    control("mMinus", (482, 305, 72, 70), "rajdhani52", AQUA, text="-")

    element((569, 70, 226, 311))
    for index, digit in enumerate("123456789"):
        x, y = (576, 648, 722)[index % 3], (77, 153, 229)[index // 3]
        control(f"bD{digit}", (x, y, 66 if index % 3 != 2 else 67, 69), "rajdhani42", KEY, text=digit)
    control("bD0", (576, 305, 139, 70), "rajdhani42", KEY, text="0")
    control("mBack", (722, 305, 67, 70), "rajdhani32", KEY, text="")
    image((738, 323, 35, 35), "modern-backspace.png")

    # Bottom status/prompt strip, preserving the reference's start/stop order.
    element((5, 388, 790, 86))
    control("bStatus", (17, 401, 89, 61), "rajdhani48")
    element((118, 401, 1, 61), background=BORDER, border_width=0)
    control("t3", (138, 398, 262, 70), "rajtext22", text="Waiting for NanoELS",
            align="left", border_width=0, text_line_space=-7)
    element((417, 409, 133, 48), "NanoELS H5\nopenHASP\nNextion UART", "lexend10",
            text_color="#A0A4A5", align="left", border_width=0)
    control("mPlay", (575, 395, 102, 72), "rajtext22", "#10B631", text="", border_width=0)
    image((610, 415, 32, 32), "modern-play.png")
    control("mStop", (685, 395, 102, 72), "rajtext22", "#C50810", text="", border_width=0)
    image((720, 415, 32, 32), "modern-stop.png")

    for original in source:
        if original.get("page") == 2:
            item = deepcopy(original)
            if "text_font" in item:
                item["text_font"] = "rajtext25"
            items.append(item)
    return items


def write_assets(root, directory):
    """Create actual panel graphics at final aspect ratios, with smooth edges."""
    from PIL import Image, ImageDraw

    for filename in ("rajdhani.ttf", "rajtext.ttf", "LICENSE-Rajdhani.txt"):
        shutil.copy2(root / "font-sources" / "modern" / filename, directory / filename)
    for filename in ("lexend.ttf", "LICENSE-Lexend.txt"):
        shutil.copy2(root / "font-sources" / "classic" / filename, directory / filename)
    scale = 4

    def canvas(size):
        image = Image.new("RGBA", (size[0] * scale, size[1] * scale))
        return image, ImageDraw.Draw(image)

    def line(draw, points, width):
        points = [(x * scale, y * scale) for x, y in points]
        draw.line(points, fill="white", width=width * scale, joint="curve")
        for x, y in points:
            radius = width * scale / 2
            draw.ellipse((x-radius, y-radius, x+radius, y+radius), fill="white")

    def save(image, filename, size):
        image.resize(size, Image.Resampling.LANCZOS).save(directory / filename)

    for kind, size, thickness in (("jog", 40, 5), ("limit", 16, 2)):
        for direction, angle in (("up", 0), ("left", 90), ("down", 180), ("right", 270)):
            image, draw = canvas((size, size))
            line(draw, [(size*.17, size*.64), (size*.5, size*.31), (size*.83, size*.64)], thickness)
            save(image.rotate(angle), f"modern-{kind}-{direction}.png", (size, size))

    image, draw = canvas((32, 32))
    draw.polygon([(6*scale, 3*scale), (28*scale, 16*scale), (6*scale, 29*scale)], fill="white")
    save(image, "modern-play.png", (32, 32))
    image, draw = canvas((32, 32))
    draw.rounded_rectangle((4*scale, 4*scale, 28*scale, 28*scale), radius=2*scale, fill="white")
    save(image, "modern-stop.png", (32, 32))
    image, draw = canvas((35, 35))
    draw.polygon([(3*scale, 17*scale), (12*scale, 7*scale), (32*scale, 7*scale),
                  (32*scale, 28*scale), (12*scale, 28*scale)], fill="white")
    draw.line([(17*scale, 13*scale), (25*scale, 22*scale)], fill=KEY, width=3*scale)
    draw.line([(25*scale, 13*scale), (17*scale, 22*scale)], fill=KEY, width=3*scale)
    save(image, "modern-backspace.png", (35, 35))
    image, draw = canvas((22, 22))
    for x, top in ((1, 12), (8, 7), (15, 2)):
        draw.rectangle((x*scale, top*scale, (x+5)*scale, 21*scale), fill="white")
    save(image, "modern-step.png", (22, 22))
    image, draw = canvas((32, 32))
    for points in (
        [(4, 8), (22, 8), (22, 2), (30, 10), (22, 18), (22, 12), (4, 12), (4, 8)],
        [(28, 24), (10, 24), (10, 30), (2, 22), (10, 14), (10, 20), (28, 20), (28, 24)],
    ):
        draw.line([(x*scale, y*scale) for x, y in points], fill="white", width=scale, joint="curve")
    save(image, "modern-reverse.png", (32, 32))

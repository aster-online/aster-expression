"""Draw a static connecting layout diagram from the five sample profiles."""
import argparse

from PIL import Image, ImageDraw, ImageFont

from validate_assets import FACE, ROOT, validate, visible

BG = "#edf2f6"
INK = "#172d43"
MINT = "#76ecdc"
CYAN = "#84f7ff"


def label(draw, xy, text, size, color):
    draw.text(xy, text, font=ImageFont.load_default(size=size), fill=color, anchor="mm")


def panel(p, pose):
    w, h = p["width"], p["height"]
    image = Image.new("RGB", (w, h), BG)
    draw = ImageDraw.Draw(image)
    for y in range(h):
        for x in range(w):
            if visible(p, x, y):
                image.putpixel((x, y), (6, 21, 37))
    slots = p["slots"]
    x, y, a, b = slots["face"]
    s = min(a / FACE[0], b / FACE[1])
    for side, openness in [(-1, pose["left_open"]), (1, pose["right_open"])]:
        u, v = x + a / 2 + side * 65 * s, y + b / 2
        dx, dy = 43 * s, 54 * s * openness
        draw.rounded_rectangle((round(u-dx), round(v-dy), round(u+dx)-1, round(v+dy)-1),
                               radius=round(29*s), fill=CYAN)
    x, y, a, b = slots["indicator"]
    d = min(a, b)
    if d < 12:
        raise ValueError("spinner needs at least 12 x 12 pixels")
    x, y = x + (a - d) // 2, y + (b - d) // 2
    draw.arc((x+1, y+1, x+d-2, y+d-2), 295, 568, fill=MINT, width=3)
    x, y, a, b = slots["status"]
    if a < 38 or b < 14:
        raise ValueError("sample status bar needs 38 x 14 pixels")
    for i in range(3):
        draw.rectangle((x+i*5, y+10-i*3, x+2+i*5, y+13), fill="#8eadc4")
    draw.rounded_rectangle((x+a-22, y+4, x+a-3, y+13), 2, outline="#8eadc4")
    draw.rectangle((x+a-19, y+7, x+a-10, y+10), fill=MINT)
    x, y, a, b = slots["caption"]
    for text in ("Connecting", "..."):
        font = ImageFont.load_default(size=max(10, min(18, b-5)))
        center = (x+a//2, y+b//2)
        l, t, r, bottom = draw.textbbox(center, text, font=font, anchor="mm")
        if x <= l and y <= t and r <= x+a and bottom <= y+b:
            draw.text(center, text, font=font, fill="#c7dced", anchor="mm")
            break
    else:
        raise ValueError("sample caption does not fit")
    return image


if __name__ == "__main__":
    data = validate()
    pose = data["animations"]["connecting"]["keyframes"][0]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--display", choices=sorted(data["displays"]))
    key = parser.parse_args().display
    if key:
        target = ROOT / "build" / f"{key}.png"
        target.parent.mkdir(exist_ok=True)
        panel(data["displays"][key], pose).save(target)
        print(target)
        raise SystemExit(0)
    samples = [("k151", "K151"), ("square", "Square"), ("round", "Circle"),
               ("portrait", "Portrait"), ("cutout", "Cutouts")]
    chart = Image.new("RGB", (1610, 472), BG)
    draw = ImageDraw.Draw(chart)
    label(draw, (805, 34), "ASTER    /    CONNECTING     +     DISPLAY PROFILES", 23, INK)
    for center, (key, name) in zip([196, 512, 794, 1048, 1414], samples, strict=True):
        screen = panel(data["displays"][key], pose)
        w, h = screen.size
        chart.paste(screen, (center-w//2, 230-h//2))
        label(draw, (center, 417), name, 22, INK)
        label(draw, (center, 445), f"{w} x {h}   /   px", 15, "#48647b")
    chart.save(ROOT / "docs/display-profiles.png")

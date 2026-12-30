"""Generate reference panels with the native renderer and host labels."""
import argparse
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from validate_assets import ROOT, validate, visible

BG = "#edf2f6"
INK = "#172d43"
MINT = "#76ecdc"
NATIVE = ROOT / "build/native/aster-preview"


def label(draw, xy, text, size, color):
    draw.text(xy, text, font=ImageFont.load_default(size=size), fill=color, anchor="mm")


def panel(p, skin, scene, ms, caption):
    w, h = p["width"], p["height"]
    with tempfile.TemporaryDirectory() as folder:
        ppm = Path(folder) / "panel.ppm"
        subprocess.run([NATIVE, p["id"], skin, scene, str(ms), ppm], check=True)
        with Image.open(ppm) as source:
            image = source.copy()
    if image.size != (w, h):
        raise ValueError("rebuild the native catalog before preview")
    for y in (range(h) if p["outline"] != "rect" or p["cutouts"] else ()):
        for x in range(w):
            if not visible(p, x, y):
                image.putpixel((x, y), (237, 242, 246))
    if caption is None or scene.startswith("setup_"):
        return image
    draw = ImageDraw.Draw(image)
    slots = p["slots"]
    if p["id"] == "k151":
        # Match the host treatment used in the approved 320 x 240 mockup.
        font_path = Path("/System/Library/Fonts/Supplemental/Arial Bold.ttf")
        def font(size):
            if font_path.exists():
                return ImageFont.truetype(str(font_path), size=size)
            return ImageFont.load_default(size=size)
        color = "#93b1b8"
        draw.text((14,16),"OFFLINE" if scene == "offline" else "ONLINE",
                  anchor="lm",font=font(12),fill=color)
        draw.text((306,16),"14%" if scene == "low" else "86%",
                  anchor="rm",font=font(12),fill=color)
        draw.text((160,218),caption,anchor="mm",font=font(16),fill=color)
        return image
    x, y, a, b = slots["status"]
    if a < 38 or b < 14:
        raise ValueError("sample status bar needs 38 x 14 pixels")
    for i in range(3):
        draw.rectangle((x+i*5, y+10-i*3, x+2+i*5, y+13), fill="#8eadc4")
    draw.rounded_rectangle((x+a-22, y+4, x+a-3, y+13), 2, outline="#8eadc4")
    draw.rectangle((x+a-19, y+7, x+a-10, y+10), fill=MINT)
    x, y, a, b = slots["caption"]
    for text in (caption, "..."):
        font = ImageFont.load_default(size=max(10, min(18, b-5)))
        center = (x+a//2, y+b//2)
        l, t, r, bottom = draw.textbbox(center, text, font=font, anchor="mm")
        if x <= l and y <= t and r <= x+a and bottom <= y+b:
            draw.text(center, text, font=font, fill="#c7dced", anchor="mm")
            break
    else:
        raise ValueError("sample caption does not fit")
    return image


def gallery(data):
    """A clickable README strip captured from the native Pixel renderer."""
    profiles = data["displays"]["k151"]
    frames = []
    for ms in range(0, 5000, 50):
        frame = Image.new("RGB", (1286, 240), "#243238")
        # Offset the cues so only one tile changes expression at a time.
        for i, (first, second, delay) in enumerate((
            ("curious", "surprised", 200), ("cuddle", "shy", 900),
            ("alarm", "alarm", 0), ("proud", "happy", 1150)
        )):
            phase = (ms + delay) % 5000
            if first == second:
                scene, time = first, phase
            else:
                start = (phase - i*250) % 5000
                scene = first if start < 2500 else second
                time = min(start % 2500, data["expressions"][scene]["duration_ms"] - 1)
            frame.paste(panel(profiles, "pixel", scene, time, None), (322*i, 0))
        frames.append(frame)
    frames[0].save(ROOT / "docs/pixel-gallery.gif", save_all=True,
                   append_images=frames[1:], duration=50, loop=0, disposal=1)


def comparison(data):
    scenes = [("connecting", 320), ("thinking", 440), ("happy", 260),
              ("caring", 470), ("surprised", 180), ("interrupt", 60)]
    chart = Image.new("RGB", (1300, 700), BG)
    draw = ImageDraw.Draw(chart)
    label(draw, (650, 30), "ASTER    /    NATIVE RGB565     +     TWO SKINS", 23, INK)
    for i, (scene, ms) in enumerate(scenes):
        x, y = 20+(i%3)*425, 66+(i//3)*310
        label(draw, (x+202, y+12), scene.upper(), 16, INK)
        for j, skin in enumerate(("classic","amber")):
            im = panel(data["displays"]["round"], skin, scene, ms, skin.capitalize())
            chart.paste(im.resize((196,196), Image.Resampling.LANCZOS), (x+j*210, y+42))
        label(draw,(x+202,y+262),f"{ms} ms",16,INK)
    chart.save(ROOT / "docs/native-frames.png")


def dialogue(data, skin):
    captions = [(0, "Connecting"), (1600, "Listening"), (2600, "Thinking"),
                (4000, "Speaking"), (6200, "Listening")]
    frames = []
    for ms in range(0, 7400, 50):
        text = next(label for time, label in reversed(captions) if ms >= time)
        frames.append(panel(data["displays"]["k151"], skin, "dialogue", ms, text))
    frames[0].save(ROOT / "docs/dialogue.gif", save_all=True, append_images=frames[1:],
                   duration=50, loop=0, disposal=1)


if __name__ == "__main__":
    data = validate()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dialogue", action="store_true")
    parser.add_argument("--gallery", action="store_true")
    parser.add_argument("--display", choices=sorted(data["displays"]))
    parser.add_argument("--skin", choices=sorted(data["skins"]), default="pixel")
    parser.add_argument("--scene", choices=sorted(data["animations"]), default="connecting")
    parser.add_argument("--ms", type=int, default=320)
    args = parser.parse_args()
    if args.ms < 0:
        parser.error("time must be nonnegative")
    if not NATIVE.exists():
        parser.error("build aster-preview under build/native first")
    if args.gallery:
        gallery(data)
        raise SystemExit(0)
    if args.dialogue:
        dialogue(data, args.skin)
        raise SystemExit(0)
    key = args.display
    if key:
        target = ROOT / "build" / f"{key}.png"
        target.parent.mkdir(exist_ok=True)
        panel(data["displays"][key], args.skin, args.scene, args.ms,
              args.scene.capitalize()).save(target)
        print(target)
        raise SystemExit(0)
    comparison(data)
    samples = [("k151", "K151"), ("square", "Square"), ("round", "Circle"),
               ("portrait", "Portrait"), ("cutout", "Cutouts")]
    chart = Image.new("RGB", (1610, 472), BG)
    draw = ImageDraw.Draw(chart)
    label(draw, (805, 34), "ASTER    /    CONNECTING     +     DISPLAY PROFILES", 23, INK)
    for center, (key, name) in zip([196, 512, 794, 1048, 1414], samples, strict=True):
        screen = panel(data["displays"][key], args.skin, "connecting", 320, "Connecting")
        w, h = screen.size
        chart.paste(screen, (center-w//2, 230-h//2))
        label(draw, (center, 417), name, 22, INK)
        label(draw, (center, 445), f"{w} x {h}   /   px", 15, "#48647b")
    chart.save(ROOT / "docs/display-profiles.png")

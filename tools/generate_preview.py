"""Generate reference panels with the native renderer and host labels."""
import argparse
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageColor, ImageDraw, ImageFont

from validate_assets import ROOT, validate, visible

BG = "#edf2f6"
INK = "#172d43"
MINT = "#76ecdc"
NATIVE = ROOT / "build/native/aster-preview"


def label(draw, xy, text, size, color):
    draw.text(xy, text, font=ImageFont.load_default(size=size), fill=color, anchor="mm")


def panel(p, skin, scene, ms, caption, background=BG):
    w, h = p["width"], p["height"]
    with tempfile.TemporaryDirectory() as folder:
        ppm = Path(folder) / "panel.ppm"
        subprocess.run([NATIVE, p["id"], skin, scene, str(ms), ppm], check=True)
        with Image.open(ppm) as source:
            image = source.copy()
    if image.size != (w, h):
        raise ValueError("rebuild the native catalog before preview")
    matte = ImageColor.getrgb(background)
    for y in (range(h) if p["outline"] != "rect" or p["cutouts"] else ()):
        for x in range(w):
            if not visible(p, x, y):
                image.putpixel((x, y), matte)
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
    # Keep both icons inside the slot, including the 12 px Cardputer bar.
    if a < 38 or b < 10:
        raise ValueError("sample status bar needs 38 x 10 pixels")
    y += (b - 10) // 2
    for i in range(3):
        draw.rectangle((x+i*5, y+6-i*3, x+2+i*5, y+9), fill="#8eadc4")
    draw.rounded_rectangle((x+a-22, y, x+a-3, y+9), 2, outline="#8eadc4")
    draw.rectangle((x+a-19, y+3, x+a-10, y+6), fill=MINT)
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


def display_profiles(data, skin):
    """Show one native frame on each profile, fitted only for the chart."""
    samples = [
        ("k151", "K151 / Core"), ("stick", "StickS3 / Plus2"),
        ("atom", "AtomS3R"), ("cardputer", "Cardputer-Adv"), ("watcher", "Watcher"),
        ("passport", "AI Passport"), ("portrait", "Portrait"), ("square", "Square"),
        ("round", "Round"), ("cutout", "Cutouts"),
    ]
    profiles = data["displays"]
    if len(samples) != len(profiles) or set(dict(samples)) != set(profiles):
        raise ValueError("update the display chart for the current catalog")
    chart = Image.new("RGB", (1800, 886), "#eaf1f2")
    draw = ImageDraw.Draw(chart)
    def font(size):
        for path in ("/System/Library/Fonts/Supplemental/Arial Bold.ttf",
                     "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"):
            if Path(path).exists():
                return ImageFont.truetype(path, size)
        return ImageFont.load_default(size=size)
    draw.text((40, 53), "Aster Expression", font=font(40), fill="#116454", anchor="lm")
    draw.text((1760, 53), "Connecting   /   " + skin.capitalize() + "   /   320 ms",
              font=font(25), fill=INK, anchor="rm")
    for i, (key, title) in enumerate(samples):
        x, y = 36 + i % 5 * 348, 104 + i // 5 * 382
        draw.rounded_rectangle((x, y, x+332, y+364), 18, fill="white")
        screen = panel(profiles[key], skin, "connecting", 320, "Connecting", "white")
        w, h = screen.size
        scale = min(288/w, 238/h)
        frame = screen.resize((round(w*scale), round(h*scale)), Image.Resampling.LANCZOS)
        chart.paste(frame, (x+166-frame.width//2, y+141-frame.height//2))
        draw.text((x+166, y+294), title, font=font(27), fill=INK, anchor="mm")
        draw.text((x+166, y+330), f"{w} × {h} px", font=font(20),
                  fill="#416076", anchor="mm")
    chart.save(ROOT / "docs/display-profiles.png")


if __name__ == "__main__":
    data = validate()
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profiles", action="store_true", help="only refresh the display chart")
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
    if not args.profiles:
        comparison(data)
    display_profiles(data, args.skin)

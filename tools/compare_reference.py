"""Compare isolated K151 RGB565 frames with the approved take or original Canvas v2 at real scale."""
import argparse
import json
import statistics
import subprocess
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
DIR = ROOT / 'build/reference'
CASES = [('happy',260), ('shy',390), ('sad',620), ('thinking',390), ('connecting',260),
         ('proud',390), ('curious',620), ('surprised',180)]


def render(binary, name, ms):
    out = DIR / f'{binary.name}.ppm'
    subprocess.run([binary,'k151','classic',name,str(ms),out],check=True)
    with Image.open(out) as im:
        return im.copy()


def score(ref, candidate):
    # Bright foreground overlap; dim text and blank pixels do not earn points.
    def mask(im):
        return im.convert('L').point(lambda value: 255 if value>=95 else 0)
    a, b = mask(ref), mask(candidate)
    return ImageChops.darker(a,b).histogram()[255]/max(1,ImageChops.lighter(a,b).histogram()[255])


def compare(binary, baseline, quick=False, legacy=False):
    DIR.mkdir(exist_ok=True, parents=True)
    source = ROOT / "tests/reference" if quick else DIR
    reviewed = ROOT / "tests/reference/take4"
    if not legacy:
        frames = json.loads((reviewed / "frames.json").read_text())
        atlas = Image.open(reviewed / "frames.png").convert("RGB")
        assert atlas.size == (18*320, 18*240) and len(frames) == 309
        positions = {tuple(frame): i for i,frame in enumerate(frames)}
    if quick:
        cases = [(p.stem.split("-")[0], int(p.stem.split("-")[1]))
                 for p in sorted(source.glob("*.png"))]
    elif legacy:
        cases = json.loads((source/"frames.json").read_text())
    else:
        cases = frames
    scores = {}
    chart = Image.new('RGB',(1008,52+len(CASES)*175),'#edf2f6')
    draw = ImageDraw.Draw(chart)
    for i,title in enumerate(['HTML v2' if legacy else 'Take 4','C++   /   before','C++   /   revised']):
        draw.text((174+330*i,25),title,font=ImageFont.load_default(size=20),
                  fill='#152e40',anchor='mm')
    for name,ms in cases:
        # Capture retains the historical static pose alongside this new blink.
        reference = "muted-blink.png" if (name,ms)==("muted",3780) else f'{name}-{ms}.png'
        if legacy:
            ref = Image.open(source/reference).convert("RGB")
        else:
            row, col = divmod(positions[name,ms],18)
            x, y = col*320, row*240
            ref = atlas.crop((x,y,x+320,y+240))
        now = render(binary,name,ms)
        images = [ref,now]
        if baseline:
            images.insert(1,render(baseline,name,ms))
        scores[f'{name}-{ms}'] = [score(ref,img) for img in images[1:]]
        if (name,ms) in CASES and baseline:
            y=52+CASES.index((name,ms))*175
            for j,im in enumerate(images):
                chart.paste(im.crop((0,32,320,198)),(14+330*j,y))
    if baseline:
        chart.save(DIR/'visual-comparison.png')
    for col in zip(*scores.values()):
        print(f'{len(col)} frames, mean IoU {statistics.mean(col):.4f}, minimum {min(col):.4f}')
    print(sorted(((round(v[-1],4),k) for k,v in scores.items()))[:12])
    target = DIR / ("quick.json" if quick else "scores.json")
    target.write_text(json.dumps(scores,indent=2))
    if not legacy:
        if len(scores) != (20 if quick else 309) or min(col) < .99:
            raise SystemExit(f"Reviewed pose regression, inspect {target}")
        return
    if quick:
        if len(scores)!=20 or any(v[-1]<(.70 if k=='idle-3780' else .93)
                                  for k,v in scores.items()):
            raise SystemExit("Visual regression, inspect build/reference/quick.json")
        return
    if len(scores)!=301 or statistics.mean(col)<.965 or min(col)<.70:
        raise SystemExit('Canvas reference regression, inspect build/reference/scores.json')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--canvas-v2',action='store_true',help='compare with the historical HTML renderer')
    parser.add_argument('--quick',action='store_true')
    parser.add_argument('--before',type=Path)
    parser.add_argument('--binary',type=Path,default=ROOT/'build/native/aster-preview')
    args=parser.parse_args()
    compare(args.binary,args.before,args.quick,args.canvas_v2)

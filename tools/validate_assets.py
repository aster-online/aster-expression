"""Validate the catalog and the visible pixels of each fixed layout."""
import json
from pathlib import Path

from jsonschema import Draft202012Validator

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
GROUPS = ("emotions", "states", "reactions", "motions", "notifications", "setup")
FACE = (248, 142)


def read(path):
    return path.read_text(encoding="utf-8")


def load(path):
    def reject_invalid(number):
        raise ValueError(f"non-finite number {number} in {path}")
    return json.loads(read(path), parse_constant=reject_invalid)


def validator(name):
    schema = load(ROOT / "schema" / f"{name}.schema.json")
    Draft202012Validator.check_schema(schema)
    return Draft202012Validator(schema).validate


def visible(p, x, y):
    w, h, r = p["width"], p["height"], p["radius"]
    if not (0 <= x < w and 0 <= y < h):
        return False
    # Pixel centers, half-open rectangles. A circle has a zero-sized inner box.
    dx = max(r - x - 0.5, x + 0.5 - (w - r), 0)
    dy = max(r - y - 0.5, y + 0.5 - (h - r), 0)
    if dx * dx + dy * dy > r * r:
        return False
    return not any(a <= x < a + c and b <= y < b + d for a, b, c, d in p["cutouts"])


def check_display(p):
    w, h, r = p["width"], p["height"], p["radius"]
    shape = p["outline"]
    if (2 * r > min(w, h) or (shape == "circle" and not w == h == 2 * r)
            or (shape == "rect" and r) or (shape == "rounded_rect" and not r)):
        raise ValueError("invalid outline radius")
    for x, y, a, b in p["cutouts"]:
        if x + a > w or y + b > h:
            raise ValueError("cutout exceeds panel")
    check_regions(p, p["slots"])
    for name, slots in p.get("setup", {}).items():
        check_regions(p, slots, padding=2)
        if name == "qr" and slots["code"][2] != slots["code"][3]:
            raise ValueError("setup code must be square")
    check_artwork(p)


def check_regions(p, slots, padding=0):
    w, h = p["width"], p["height"]
    occupied = []
    for name, box in slots.items():
        x, y, a, b = box
        if x + a > w or y + b > h:
            raise ValueError(f"{name} exceeds panel")
        for other, (u, v, c, d) in occupied:
            if x < u + c and u < x + a and y < v + d and v < y + b:
                raise ValueError(f"{name} overlaps {other}")
        occupied.append((name, box))
        for j in range(y-padding, y+b+padding):
            for i in range(x-padding, x+a+padding):
                if not visible(p, i, j):
                    raise ValueError(f"{name} obscured at ({i},{j})")


def check_artwork(p):
    w, h = p["width"], p["height"]
    if "artwork" in p:
        x,y,a,b = p["artwork"]
        if x+a > w or y+b > h:
            raise ValueError("artwork exceeds display")
        for name,(u,v,c,d) in p["slots"].items():
            if name in ("face", "indicator"):
                if u < x or v < y or u+c > x+a or v+d > y+b:
                    raise ValueError("artwork must contain both drawing slots")
            elif x < u+c and u < x+a and y < v+d and v < y+b:
                raise ValueError(f"artwork overlaps {name}")
        if not all(visible(p,i,j) for i in range(x,x+a) for j in range(y,y+b)):
            raise ValueError("artwork obscured")
    if min(p["slots"]["indicator"][2:]) < 12:
        raise ValueError("indicator too small")
    _, _, a, b = p["slots"]["face"]
    if min(a / FACE[0], b / FACE[1]) < 0.5:
        raise ValueError("face too small for this layout")


def check_animation(item):
    times = [frame["at_ms"] for frame in item["keyframes"]]
    if times[0] != 0 or times != sorted(set(times)):
        raise ValueError(f"invalid timeline {item['id']}")
    frames = item["keyframes"]
    if item["repeat"]:
        def endpoint(frame):
            return {k: v for k, v in frame.items() if k not in ("at_ms", "easing")}
        if endpoint(frames[0]) != endpoint(frames[-1]):
            raise ValueError(f"loop seam {item['id']}")


def validate():
    labels = load(ROOT / "schema/labels.json")
    validator("emotion")(labels)
    if [i["class_id"] for i in labels] != list(range(8)):
        raise ValueError("label order")
    mapping = {i["id"]: i for i in labels}
    if len(mapping) != len(labels):
        raise ValueError("duplicate label")
    kinds = {"displays": "display", "animations": "animation",
             "skins": "skin", "capabilities": "capabilities"}
    validators = {name: validator(name) for name in (*kinds.values(), "expression")}
    skins, caps = {}, {}
    entries, displays, animations = {}, {}, {}
    for path in sorted(ASSETS.rglob("*.json")):
        group = path.parent.name
        kind = kinds.get(group, "expression")
        item = load(path)
        validators[kind](item)
        key = item["id"]
        if key != path.stem:
            raise ValueError(f"filename mismatch {path}")
        target = {"display": displays, "expression": entries, "animation": animations,
                  "skin": skins, "capabilities": caps}[kind]
        if key in target:
            raise ValueError(f"duplicate {key}")
        target[key] = item
        if kind == "display":
            check_display(item)
        elif kind == "animation":
            check_animation(item)
        elif kind == "expression":
            is_label = group == "emotions"
            expected = mapping.get(key, {})
            if (item["group"] != group or group not in GROUPS
                    or item["requires_classifier"] != is_label
                    or is_label != bool(expected)
                    or item["class_id"] != expected.get("class_id")
                    or (is_label and item["title"] != expected["title"])):
                raise ValueError(f"invalid assignment {path}")
    if not skins or not caps or not displays or mapping.keys() - entries.keys():
        raise ValueError("missing skin, capabilities, display or emotion")
    if animations.keys() != entries.keys():
        raise ValueError("missing expression or animation")
    return {"version": 2, "labels": labels, "expressions": entries,
            "displays": displays, "animations": animations, "skins": skins,
            "capabilities": caps}


if __name__ == "__main__":
    data = validate()
    print({k: len(v) for k, v in data.items() if k != "version"})

"""Build a file://-friendly Studio with its own C++ WebAssembly module."""
import argparse
import base64
import json
import os
import re
import subprocess
import sys
from pathlib import Path

from compile_assets import HEADER, render
from validate_assets import ROOT, load, validate

DEST = ROOT / "build/studio"
SRC = ROOT / "studio/src"
WASM = DEST / "engine.wasm"


def packed(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c")


def compile_engine(data):
    if HEADER.read_text(encoding="utf-8") != render(data):
        raise SystemExit("Rebuild assets with python tools/compile_assets.py")
    panels = sorted(data["displays"])
    skins = sorted(data["skins"])
    max_pixels = max(p["width"] * p["height"] for p in data["displays"].values())
    header = DEST / "StudioCatalog.hpp"
    header.write_text(
        "namespace studio {\n"
        f"constexpr unsigned maxPixels = {max_pixels};\n"
        "constexpr const char* panels[] = {" + ",".join(map(packed, panels)) + "};\n"
        "constexpr const char* skins[] = {" + ",".join(map(packed, skins)) + "};\n"
        "}\n", encoding="utf-8")
    manifest = (ROOT / "engine/sources.cmake").read_text(encoding="utf-8")
    sources = ["engine/" + name for name in re.findall(r'\$\{CMAKE_CURRENT_LIST_DIR\}/(src/[\w/]+\.cpp)"', manifest)]
    if not sources or len(sources) != manifest.count(".cpp"):
        raise SystemExit("Unrecognized source entry in engine/sources.cmake")
    env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(DEST / "zig-global"),
               ZIG_LOCAL_CACHE_DIR=str(DEST / "zig-local"))
    subprocess.run([sys.executable, "-m", "ziglang", "c++", "-target", "wasm32-wasi",
                    "-mexec-model=reactor", "-std=c++17", "-O3", "-fno-exceptions",
                    "-fno-rtti", "-DNDEBUG", "-ffp-contract=off", "-Wl,--strip-all",
                    "-Wl,--export=renderFrame", "-Wl,--export=compose", "-Wl,--export=glyphs",
                    "-Wl,--export=coverage", "-Wl,--export=buffer",
                    "-Iengine/include", "-Itools", "-Ibuild/studio", *sources,
                    "engine/bindings/wasm/Studio.cpp", "-o", str(WASM)],
                   cwd=ROOT, env=env, check=True)


def package(data):
    order = load(SRC / "gallery/order.json")
    zh = load(ROOT / "locales/zh-CN/scenes.json")
    ids = sorted(data["animations"])
    if sorted(sum(order, [])) != ids or sorted(zh) != ids:
        raise SystemExit("Studio order or Chinese locale does not match the catalog")
    titles = {"en": {key: data["expressions"][key]["title"] for key in ids},
              "zh": {key: zh[key]["title"] for key in ids}}
    for locale in ("ja", "ko", "es"):
        names = load(ROOT / f"locales/{locale}/titles.json")
        if sorted(names) != ids or not all(isinstance(v, str) and v.strip() for v in names.values()):
            raise SystemExit(f"Missing or invalid {locale} scene titles")
        titles[locale] = names
    catalog = dict(groups=order, zh=zh, titles=titles, scenes=[data["expressions"][key] for key in ids],
                   panels=[data["displays"][key] for key in sorted(data["displays"])],
                   skins=[data["skins"][key] for key in sorted(data["skins"])],
                   labels=data["labels"])
    html = (SRC / "index.html").read_text()
    files = ["simulator/wasm.js", "gallery/gallery.js", "gallery/wall.js", "timeline/player.js", "simulator/comparison.js", "studio.js"]
    script = "\n".join((SRC / name).read_text() for name in files)
    html = html.replace("/*STYLE*/", (SRC / "studio.css").read_text())
    html = html.replace("/*SCRIPT*/", script).replace("/*CATALOG*/", packed(catalog))
    html = html.replace("__WASM__", base64.b64encode(WASM.read_bytes()).decode())
    out = DEST / "Aster-Studio.html"
    out.write_text(html, encoding="utf-8")
    print(out, out.stat().st_size, "bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wasm-only", action="store_true")
    parser.add_argument("--ui-only", action="store_true")
    args = parser.parse_args()
    payload = validate()
    DEST.mkdir(exist_ok=True, parents=True)
    if not args.ui_only:
        compile_engine(payload)
    if not args.wasm_only:
        package(payload)

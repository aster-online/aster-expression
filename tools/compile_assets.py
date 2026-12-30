"""Build a deterministic review bundle. Not a firmware image."""
import json

from validate_assets import ROOT, validate


if __name__ == "__main__":
    payload = validate()
    target = ROOT / "build/catalog.json"
    target.parent.mkdir(exist_ok=True)
    target.write_text(json.dumps(payload, ensure_ascii=False, sort_keys=True) + "\n",
                      encoding="utf-8")
    print(target)

import unittest
from copy import deepcopy

from jsonschema.exceptions import ValidationError

from tools.compile_assets import HEADER, keyframe, render
from tools.validate_assets import check_animation, validate, validator


class ResourceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.catalog = validate()

    def test_tables_match_catalog(self):
        self.assertEqual(HEADER.read_text(encoding="utf-8"), render(self.catalog))
        self.assertEqual(set(self.catalog["expressions"]), set(self.catalog["animations"]))

    def test_k151_canvas(self):
        slots = self.catalog["displays"]["k151"]["slots"]
        x, y, w, h = slots["face"]
        self.assertEqual((x+w/2, y+h/2), (160, 119))
        self.assertGreaterEqual(w, 130+86+2*25)
        for name in ("face", "indicator"):
            _, y, _, h = slots[name]
            self.assertGreaterEqual(y, 41)
            self.assertLessEqual(y+h, 197)

    def test_loop_seam(self):
        a = deepcopy(self.catalog["animations"]["connecting"])
        a["keyframes"][-1]["x"] = .5
        with self.assertRaisesRegex(ValueError, "seam"):
            check_animation(a)

    def test_keyframe_order(self):
        a = deepcopy(self.catalog["animations"]["connecting"])
        a["keyframes"][1]["at_ms"] = 0
        with self.assertRaisesRegex(ValueError, "timeline"):
            check_animation(a)

    def test_nested_overrides(self):
        k = keyframe({"both": {"width": .73}, "left": {"height": .88}},
                     {"at_ms": 20, "both": {"height": .81}, "right": {"width": .92}})
        self.assertIn("0.73f, 0.81f", k)
        self.assertIn("0.92f, 0.81f", k)

    def test_invalid_pose(self):
        a = deepcopy(self.catalog["animations"]["connecting"])
        for name, value in (("rotation", 60), ("opacity", 2), ("bad_field", 0)):
            a["keyframes"][0]["right"] = {name: value}
            with self.assertRaises(ValidationError):
                validator("animation")(a)

    def test_invalid_capabilities(self):
        c = self.catalog["capabilities"]["compact"]
        for name, value in (("pixel_format", "MONO"), ("max_fps", 0), ("max_buffer_bytes", 1)):
            with self.assertRaises(ValidationError):
                validator("capabilities")(c | {name: value})

    def test_invalid_skin(self):
        s = self.catalog["skins"]["classic"]
        for name, value in (("width", -1), ("accent", "blue"), ("spacing", 0), ("pixel_size", 1), ("pixel_size", 8.5)):
            with self.assertRaises(ValidationError):
                validator("skin")(s | {name: value})

import unittest
from copy import deepcopy

from jsonschema.exceptions import ValidationError

from aster_emotion import Emotion
from tools.validate_assets import check_display, validate, validator


class CatalogTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = validate()

    def profile(self, key="k151"):
        return deepcopy(self.data["displays"][key])

    def test_labels(self):
        labels = self.data["labels"]
        self.assertEqual([item["id"] for item in labels], [m.name.lower() for m in Emotion])
        self.assertEqual([item["class_id"] for item in labels], [m.value for m in Emotion])

    def test_scenarios(self):
        entries = self.data["expressions"]
        self.assertEqual(len(entries), 46)
        self.assertEqual(sum(e["requires_classifier"] for e in entries.values()), 8)
        self.assertIn("connecting", self.data["animations"])

    def test_profiles(self):
        self.assertTrue({"k151", "square", "portrait", "round", "cutout",
                         "stick", "atom", "cardputer", "watcher", "passport"}
                        <= self.data["displays"].keys())

    def test_setup_profiles(self):
        for panel in self.data["displays"].values():
            self.assertEqual(set(panel["setup"]), {"wait", "qr", "result"})
            pages = panel["setup"]
            self.assertEqual(pages["wait"]["shell"][2:], pages["result"]["shell"][2:])
            for layout in pages.values():
                width, height = layout["shell"][2:]
                self.assertLessEqual(abs(width - height * 110 / 78), 1)
            qr = pages["qr"]
            self.assertEqual(qr["code"][2], qr["code"][3])
            # The 128 px Atom mockup reserves a side column for the avatar.
            minimum = 84 if panel["id"] == "atom" else 128
            self.assertGreaterEqual(qr["code"][2], minimum)
            self.assertIn("bluetooth", qr)
            self.assertIn("exit", qr)
        for page in self.profile("portrait")["setup"].values():
            for name in ("wifi", "bluetooth", "exit"):
                if name in page:
                    self.assertGreaterEqual(page[name][3], 40)

    def test_setup_cutouts_and_curves(self):
        for profile, item, rect in [
            ("cutout", "shell", [186, 12, 82, 51]),
            ("cutout", "bluetooth", [208, 125, 84, 41]),
            ("round", "shell", [4, 9, 58, 34]),
        ]:
            p = self.profile(profile)
            p["setup"]["qr"][item] = rect
            with self.assertRaisesRegex(ValueError, "obscured"):
                check_display(p)

    def test_setup_code(self):
        p = self.profile("portrait")
        p["setup"]["qr"]["code"][3] -= 1
        with self.assertRaisesRegex(ValueError, "square"):
            check_display(p)
        p = self.profile("portrait")
        p["setup"]["qr"]["exit"][1] = 245
        with self.assertRaisesRegex(ValueError, "overlaps"):
            check_display(p)

    def test_round_corner(self):
        p = self.profile("round")
        p["slots"]["status"] = [0, 0, 60, 20]
        with self.assertRaisesRegex(ValueError, "obscured"):
            check_display(p)

    def test_internal_camera_hole(self):
        p = self.profile()
        p["cutouts"] = [[90, 110, 6, 6]]
        with self.assertRaisesRegex(ValueError, "face obscured"):
            check_display(p)

    def test_caption_collision(self):
        p = self.profile()
        p["slots"]["caption"][1] = 189
        with self.assertRaisesRegex(ValueError, "overlaps"):
            check_display(p)

    def test_indicator_over_eye(self):
        p = self.profile()
        p["slots"]["indicator"][0] -= 1
        with self.assertRaisesRegex(ValueError, "overlaps"):
            check_display(p)

    def test_invalid_circle(self):
        p = self.profile("round")
        p["radius"] -= 1
        with self.assertRaisesRegex(ValueError, "radius"):
            check_display(p)

    def test_small_layout(self):
        p = self.profile()
        p["slots"]["face"] = [40, 50, 100, 50]
        with self.assertRaisesRegex(ValueError, "too small"):
            check_display(p)

    def test_invalid_rect(self):
        p = self.profile()
        p["slots"]["face"][0] = -1
        with self.assertRaises(ValidationError):
            validator("display")(p)

    def test_caption_outside(self):
        p = self.profile()
        p["slots"]["caption"][1] = 214
        with self.assertRaisesRegex(ValueError, "exceeds"):
            check_display(p)

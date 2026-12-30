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
        self.assertEqual(len(entries), 45)
        self.assertEqual(sum(e["requires_classifier"] for e in entries.values()), 8)
        self.assertIn("connecting", self.data["animations"])

    def test_profiles(self):
        self.assertTrue({"k151", "square", "portrait", "round", "cutout"}
                        <= self.data["displays"].keys())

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

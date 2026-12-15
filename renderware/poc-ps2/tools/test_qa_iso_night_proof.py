#!/usr/bin/env python3
"""Lokale Tests fuer tools/qa_iso_night_proof.py (Ticket 297-night).

Schwerpunkt: Fotomodus-Eintritt. In main_ps2.cpp schaltet R3
thirdPerson um (Spawn true); der Fotomodus laeuft nur, wenn ein
Umschalt auf true landet (ppOnEnter). Der Pad-Plan braucht daher
zwei R3-Taps vor dem ersten R1. validate_pad_plan simuliert genau
das; parse_photo_log prueft die Spiel-printf-Zeile
"photo polish frame=... light=..." im Emulator-Log.

Ohne PCSX2/Xvfb/Pillow lauffaehig:  python3 test_qa_iso_night_proof.py
"""
import importlib.util
import os
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_SPEC = importlib.util.spec_from_file_location(
    "qa_iso_night_proof", os.path.join(_HERE, "qa_iso_night_proof.py"))
qa = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(qa)


def _img(lum, warm):
    return {"mean_luminance": lum, "warm_index": warm,
            "nonblack_pct": 80.0, "popup": False, "present": True}


def _good_images():
    return {
        "01_goldstunde": _img(120.0, 0.20),
        "02_sternennacht": _img(30.0, -0.10),
        "03_postkarte": _img(28.0, -0.10),
        "04_regenabend": _img(60.0, -0.05),
    }


class PadPlanPhotoTest(unittest.TestCase):
    def test_plan_reaches_all_shot_presets(self):
        self.assertEqual(qa.validate_pad_plan(qa.build_pad_plan()), [])

    def test_single_r3_tap_would_warn(self):
        # Regression: den zweiten Eintritts-Tap entfernen (alter Stand
        # mit nur einem R3-Tap) muss der Simulator als Foto-Aus melden.
        plan = list(qa.build_pad_plan())
        r3_at = [i for i, s in enumerate(plan) if s == ("tap", "R3")]
        self.assertGreaterEqual(len(r3_at), 2)
        del plan[r3_at[1]]
        problems = qa.validate_pad_plan(plan)
        self.assertTrue(problems)
        self.assertTrue(any("Fotomodus aus" in p for p in problems))

    def test_r3_tap_count_enter_plus_exit(self):
        plan = qa.build_pad_plan()
        taps = [s[1] for s in plan if s[0] == "tap"]
        self.assertEqual(taps.count("R3"), qa.PHOTO_ENTER_R3_TAPS + 1)

    def test_tap_order_from_first_r3(self):
        plan = qa.build_pad_plan()
        first_r3 = plan.index(("tap", "R3"))
        tail = [s for s in plan[first_r3:] if s[0] in ("tap", "shot")]
        self.assertEqual(tail, [
            ("tap", "R3"), ("tap", "R3"),
            ("tap", "R1"), ("shot", "01_goldstunde"),
            ("tap", "R1"), ("shot", "02_sternennacht"),
            ("tap", "SQUARE"), ("shot", "03_postkarte"),
            ("tap", "R1"), ("tap", "R1"), ("shot", "04_regenabend"),
            ("tap", "R3"),
        ])


class PhotoLogTest(unittest.TestCase):
    def test_sample_log_has_all_markers(self):
        got = qa.parse_photo_log(qa.SAMPLE_LOG)
        self.assertTrue(got["goldstunde"])
        self.assertTrue(got["sternennacht"])
        self.assertTrue(got["postkarte"])
        self.assertTrue(got["regenabend"])

    def test_empty_log_has_no_markers(self):
        got = qa.parse_photo_log("")
        self.assertFalse(got["goldstunde"])
        self.assertFalse(got["sternennacht"])
        self.assertFalse(got["postkarte"])
        self.assertFalse(got["regenabend"])

    def test_live_only_log_is_not_enough(self):
        got = qa.parse_photo_log(
            "(1.0) photo polish frame=REIN light=LIVE\n")
        self.assertFalse(got["goldstunde"])
        self.assertFalse(got["regenabend"])

    def test_evaluate_gate_fails_without_photo_log(self):
        boot_s = qa.parse_boot_times(qa.SAMPLE_LOG)["boot_s"]
        stats = qa.parse_frame_stats(qa.SAMPLE_LOG)
        passed, checks = qa.evaluate_night(
            boot_s, stats, _good_images(),
            photo_log=qa.parse_photo_log(""))
        self.assertFalse(passed)
        self.assertTrue(any(c["name"].startswith("photo_log_")
                            and not c["pass"] for c in checks))

    def test_evaluate_passes_with_photo_log(self):
        boot_s = qa.parse_boot_times(qa.SAMPLE_LOG)["boot_s"]
        stats = qa.parse_frame_stats(qa.SAMPLE_LOG)
        passed, _checks = qa.evaluate_night(
            boot_s, stats, _good_images(),
            photo_log=qa.parse_photo_log(qa.SAMPLE_LOG))
        self.assertTrue(passed)


class PadMappingTest(unittest.TestCase):
    def test_forced_ini_and_key_roundtrip(self):
        patched = qa.patch_ini_text("")
        self.assertIn("R3 = Keyboard/R", patched)
        self.assertIn("R1 = Keyboard/E", patched)
        keys = qa.parse_pad_keys(patched)
        self.assertEqual(keys["R3"], "r")
        self.assertEqual(keys["R1"], "e")
        self.assertEqual(keys["L1"], "q")
        self.assertEqual(keys["SQUARE"], "j")
        self.assertEqual(keys["CROSS"], "k")


if __name__ == "__main__":
    unittest.main(verbosity=2)

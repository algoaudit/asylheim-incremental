#!/usr/bin/env python3
"""Lokale Tests fuer tools/qa_iso_night_proof.py (Ticket 297-night, 319-nightcrop).

Schwerpunkt 297-night: Fotomodus-Eintritt. In main_ps2.cpp schaltet R3
thirdPerson um (Spawn true); der Fotomodus laeuft nur, wenn ein
Umschalt auf true landet (ppOnEnter). Der Pad-Plan braucht daher
zwei R3-Taps vor dem ersten R1. validate_pad_plan simuliert genau
das; parse_photo_log prueft die Spiel-printf-Zeile
"photo polish frame=... light=..." im Emulator-Log.

Schwerpunkt 319-nightcrop: Zuschnitt der Nacht-Screenshots.
Belegte Korrektur aus 306-menu (qa_iso_visual_proof.py): Das
Spielfenster liegt im 800x600-Root-Bild bei (0,0) mit 640x480
(kein Window-Manager in Xvfb), der alte Zentrumsschnitt
(links=80, oben=76) schnitt oben Spielflaeche ab und zaehlte
Desktop-Pixel als nicht-schwarz. extract_game_area muss deshalb
auf das echte Fenster-Rechteck des eigenen Emulators
(xdotool-Geometrie) zuschneiden; das unveraenderte Root-Bild
bleibt als <shot>_full.png erhalten und ohne eigenes Fenster
(keine fremden Fenster) bleibt der Zentrumsschnitt Fallback.
NONBLACK_MIN bleibt 15.0 (Nacht-Schwelle), Pad/Fotolog/Cleanup
und alle Schwellen bleiben unveraendert.

Ohne PCSX2/Xvfb lauffaehig:  python3 test_qa_iso_night_proof.py
Die Zuschnitt-Tests brauchen Pillow (skip ohne Pillow); die
297-night-Tests laufen auch ohne Pillow.
"""
import importlib.util
import os
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_SPEC = importlib.util.spec_from_file_location(
    "qa_iso_night_proof", os.path.join(_HERE, "qa_iso_night_proof.py"))
qa = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(qa)

try:
    from PIL import Image
except ImportError:
    Image = None

needs_pil = unittest.skipUnless(Image is not None, "Pillow fehlt")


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


def _root_with_window_at_origin(marker_y=20, marker_x=10):
    """800x600-Rootbild wie im Live-Lauf: Desktop grau (25,25,25),
    Spielfenster 640x480 bei (0,0) mit hellem Markerbalken weit
    oben (der alte Zentrumsschnitt bei y=76 muss ihn koepfen).
    """
    img = Image.new("RGB", (800, 600), (25, 25, 25))
    win = Image.new("RGB", (640, 480), (8, 11, 16))
    for x in range(marker_x, marker_x + 120):
        for y in range(marker_y, marker_y + 10):
            win.putpixel((x, y), (255, 180, 90))
    img.paste(win, (0, 0))
    return img


def _marker_found(img, y_lo, y_hi):
    w, h = img.size
    data = img.convert("RGB").load()
    found = []
    for y in range(max(0, y_lo), min(h, y_hi)):
        for x in range(w):
            if data[x, y] == (255, 180, 90):
                found.append(y)
                break
    return found


class ParseWindowGeometryTest(unittest.TestCase):
    def test_shell_output(self):
        text = "WINDOW=4194305\nX=0\nY=0\nWIDTH=640\nHEIGHT=480\n"
        self.assertEqual(qa.parse_window_geometry(text), (0, 0, 640, 480))

    def test_negative_offset(self):
        text = "WINDOW=1\nX=-12\nY=30\nWIDTH=800\nHEIGHT=600\n"
        self.assertEqual(qa.parse_window_geometry(text),
                         (-12, 30, 800, 600))

    def test_garbage_is_none(self):
        self.assertIsNone(qa.parse_window_geometry(""))
        self.assertIsNone(qa.parse_window_geometry("WINDOW=1\nX=0\n"))
        self.assertIsNone(qa.parse_window_geometry(
            "X=abc\nY=0\nWIDTH=640\nHEIGHT=480\n"))


class PickWindowRectTest(unittest.TestCase):
    def test_prefers_exact_standard_window(self):
        rects = [(0, 0, 1024, 720), (0, 0, 640, 480)]
        self.assertEqual(qa.pick_window_rect(rects), (0, 0, 640, 480))

    def test_smallest_candidate_otherwise(self):
        rects = [(0, 0, 1024, 720), (5, 6, 800, 600)]
        self.assertEqual(qa.pick_window_rect(rects), (5, 6, 800, 600))

    def test_too_small_or_empty_is_none(self):
        self.assertIsNone(qa.pick_window_rect([]))
        self.assertIsNone(qa.pick_window_rect([None]))
        self.assertIsNone(qa.pick_window_rect([(0, 0, 320, 200)]))


@needs_pil
class ExtractGameAreaTest(unittest.TestCase):
    def test_window_at_origin_not_clipped(self):
        # Regression (306-menu / 319-nightcrop): Der alte
        # Zentrumsschnitt ab (80,76) koepft den Marker bei
        # Fenster-y=20. Der neue Zuschnitt auf das echte Fenster
        # (0,0,640,480) muss ihn enthalten (480->448 skaliert).
        root = _root_with_window_at_origin(marker_y=20)
        out = qa.extract_game_area(root, (0, 0, 640, 480))
        self.assertIsNotNone(out)
        self.assertEqual(out.size, (qa.GAME_W, qa.GAME_H))
        hits = _marker_found(out, 0, 60)
        self.assertTrue(hits, "Marker oben wurde abgeschnitten")
        old = qa.crop_game_area(root)
        self.assertEqual(old.size, (qa.GAME_W, qa.GAME_H))
        self.assertFalse(_marker_found(old, 0, 60))

    def test_centred_window_also_works(self):
        root = Image.new("RGB", (800, 600), (25, 25, 25))
        win = Image.new("RGB", (640, 480), (8, 11, 16))
        for x in range(10, 130):
            for y in range(20, 30):
                win.putpixel((x, y), (255, 180, 90))
        root.paste(win, (80, 60))
        out = qa.extract_game_area(root, (80, 60, 640, 480))
        self.assertEqual(out.size, (qa.GAME_W, qa.GAME_H))
        self.assertTrue(_marker_found(out, 0, 60))

    def test_rect_clamped_to_image(self):
        root = _root_with_window_at_origin()
        out = qa.extract_game_area(root, (-20, -10, 640, 480))
        self.assertIsNotNone(out)
        self.assertEqual(out.size, (qa.GAME_W, qa.GAME_H))

    def test_tiny_or_missing_rect_is_none(self):
        root = _root_with_window_at_origin()
        self.assertIsNone(qa.extract_game_area(root, None))
        self.assertIsNone(qa.extract_game_area(root, (0, 0, 32, 32)))
        self.assertIsNone(qa.extract_game_area(root, (9000, 9000, 640, 480)))


class GateUnchangedTest(unittest.TestCase):
    def test_nonblack_min_stays_15(self):
        # 319-nightcrop darf die Nacht-Schwelle nicht anfassen
        # (15 % statt 60 % wie im Tages-Visual-Proof).
        self.assertEqual(qa.NONBLACK_MIN, 15.0)
        self.assertEqual(qa.NONBLACK_THRESHOLD, 16)

    def test_other_thresholds_preserved(self):
        self.assertEqual(qa.BOOT_LIMIT_S, 4.0)
        self.assertEqual(qa.STEADY_MEDIAN_LIMIT_MS, 20.5)
        self.assertEqual(qa.STEADY_MAX_LIMIT_MS, 21.5)
        self.assertEqual(qa.FRAME0_WARN_MS, 40.0)
        self.assertEqual((qa.WINDOW_W, qa.WINDOW_H), (640, 480))

    def test_dark_night_still_fails_nonblack(self):
        if Image is None:
            self.skipTest("Pillow fehlt")
        img = Image.new("RGB", (qa.GAME_W, qa.GAME_H), (8, 11, 16))
        self.assertLess(qa.nonblack_percent(img), qa.NONBLACK_MIN)


@needs_pil
class ShotExtractionTest(unittest.TestCase):
    """LiveRun.shot: Root-Bild -> Fensterausschnitt, _full bleibt."""

    def _run_shot(self, fake_xd, shot_name="01_goldstunde"):
        import tempfile
        from types import SimpleNamespace
        from unittest import mock

        def fake_import(argv, **kw):
            root = _root_with_window_at_origin(marker_y=20)
            root.save(argv[-1])
            return SimpleNamespace(returncode=0)

        run = object.__new__(qa.LiveRun)
        with tempfile.TemporaryDirectory() as tmp:
            run.args = SimpleNamespace(out_dir=tmp)
            run.env = {}
            with mock.patch.object(qa.LiveRun, "xd", fake_xd), \
                    mock.patch.object(qa.subprocess, "run", fake_import):
                self.assertTrue(run.shot(shot_name))
            with Image.open(os.path.join(tmp, shot_name + ".png")) as shot_img:
                shot_img.load()
                size = shot_img.size
                marker = bool(_marker_found(shot_img, 0, 60))
            full_path = os.path.join(tmp, shot_name + "_full.png")
            full_size = None
            full_marker = False
            if os.path.exists(full_path):
                with Image.open(full_path) as full_img:
                    full_img.load()
                    full_size = full_img.size
                    full_marker = bool(_marker_found(full_img, 0, 60))
            return size, full_size, marker, full_marker

    def test_shot_uses_real_window_geometry(self):
        def fake_xd(self, *argv):
            if argv[0] == "search":
                return "111\n222\n"
            if argv[0] == "getwindowname":
                return "[SLES_999.99]" if argv[1] == "222" else "PCSX2"
            if argv[0] == "getwindowgeometry":
                if argv[-1] == "222":
                    return "WINDOW=222\nX=0\nY=0\nWIDTH=640\nHEIGHT=480\n"
                return "WINDOW=111\nX=0\nY=0\nWIDTH=1024\nHEIGHT=720\n"
            return ""

        size, full_size, marker, full_marker = self._run_shot(fake_xd)
        self.assertEqual(size, (qa.GAME_W, qa.GAME_H))
        self.assertEqual(full_size, (800, 600))  # Root-Evidenz bleibt
        self.assertTrue(marker)  # Oberkante nicht abgeschnitten
        self.assertTrue(full_marker)  # Root-Bild unveraendert erhalten

    def test_shot_without_geometry_keeps_root(self):
        def fake_xd(self, *argv):
            return ""

        size, full_size, _marker, _full_marker = self._run_shot(fake_xd)
        # Fallback: Root-Bild unveraendert, analyze_images_night
        # schneidet spaeter wie bisher per crop_game_area zu.
        self.assertEqual(size, (800, 600))
        self.assertIsNone(full_size)

    def test_shot_foreign_window_only_keeps_root(self):
        # Fallback ohne fremde Fenster: Nur fremde Fenster (kein
        # PCSX2/SLES-Name), selbst mit 640x480-Geometrie, duerfen
        # nie als Spielfenster gewaehlt werden.
        def fake_xd(self, *argv):
            if argv[0] == "search":
                return "111\n222\n"
            if argv[0] == "getwindowname":
                return "Firefox" if argv[1] == "111" else "Files"
            if argv[0] == "getwindowgeometry":
                return "WINDOW=%s\nX=0\nY=0\nWIDTH=640\nHEIGHT=480\n" % argv[-1]
            return ""

        size, full_size, _marker, _full_marker = self._run_shot(fake_xd)
        self.assertEqual(size, (800, 600))
        self.assertIsNone(full_size)

    def test_shot_own_window_wins_over_foreign(self):
        # Fremdes 640x480-Fenster an (80,60) darf das eigene
        # (0,0)-Fenster nicht verdraengen: Marker bliebe sonst weg.
        def fake_xd(self, *argv):
            if argv[0] == "search":
                return "111\n222\n"
            if argv[0] == "getwindowname":
                return "[SLES_999.99]" if argv[1] == "222" else "Firefox"
            if argv[0] == "getwindowgeometry":
                if argv[-1] == "222":
                    return "WINDOW=222\nX=0\nY=0\nWIDTH=640\nHEIGHT=480\n"
                return "WINDOW=111\nX=80\nY=60\nWIDTH=640\nHEIGHT=480\n"
            return ""

        size, full_size, marker, _full_marker = self._run_shot(fake_xd)
        self.assertEqual(size, (qa.GAME_W, qa.GAME_H))
        self.assertEqual(full_size, (800, 600))
        self.assertTrue(marker)


if __name__ == "__main__":
    unittest.main(verbosity=2)

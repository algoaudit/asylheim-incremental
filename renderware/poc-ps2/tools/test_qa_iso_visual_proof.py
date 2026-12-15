#!/usr/bin/env python3
"""Lokale Tests fuer tools/qa_iso_visual_proof.py (Ticket 306-menu).

Schwerpunkt: Zuschnitt des Menue-Screenshots. Beleglage (final11/
final12): Das Spielfenster liegt im 800x600-Root-Bild bei (0,0) mit
640x480 (kein Window-Manager in Xvfb), der alte Zentrumsschnitt
(links=80, oben=76) schnitt dem Menue-Titel die Oberkante ab und
zaehlte Desktop-Pixel als nicht-schwarz. extract_game_area muss
deshalb auf das echte Fenster-Rechteck (xdotool-Geometrie)
zuschneiden. Raender bleiben unveraendert: NONBLACK_MIN bleibt
60.0, es wird nichts aufgehellt - ein korrekt beschnittenes dunkles
Menuebild darf die 60-%-Pruefung weiterhin nicht bestehen.

Ohne PCSX2/Xvfb lauffaehig:  python3 test_qa_iso_visual_proof.py
Braucht Pillow (wird auf dem VPS fuer den QA-Lauf ohnehin benoetigt).
"""
import importlib.util
import os
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_SPEC = importlib.util.spec_from_file_location(
    "qa_iso_visual_proof", os.path.join(_HERE, "qa_iso_visual_proof.py"))
qa = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(qa)

try:
    from PIL import Image
except ImportError:
    Image = None

needs_pil = unittest.skipUnless(Image is not None, "Pillow fehlt")


def _root_with_window_at_origin(marker_y=20, marker_x=10):
    """800x600-Rootbild wie im Live-Lauf: Desktop grau (25,25,25),
    Spielfenster 640x480 bei (0,0) mit hellem Markerbalken weit
    oben (simuliert die Titelzeile des Menues bei Spiel-y~62,
    im gestreckten Fenster bei Bildschirm-y~66; hier bewusst noch
    hoeher, damit auch der alte Schnitt bei y=76 ihn koepfen muss).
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
        # Regression (306-menu): Der alte Zentrumsschnitt ab
        # (80,76) koepft den Marker bei Fenster-y=20. Der neue
        # Zuschnitt auf das echte Fenster (0,0,640,480) muss ihn
        # vollstaendig enthalten (vertikal 480->448 skaliert).
        root = _root_with_window_at_origin(marker_y=20)
        out = qa.extract_game_area(root, (0, 0, 640, 480))
        self.assertIsNotNone(out)
        self.assertEqual(out.size, (qa.GAME_W, qa.GAME_H))
        hits = _marker_found(out, 0, 60)
        self.assertTrue(hits, "Marker (Titel) wurde oben abgeschnitten")
        # Alter Schnitt zum Vergleich: muss den Marker verlieren.
        old = qa.crop_game_area(root)
        self.assertEqual(old.size, (qa.GAME_W, qa.GAME_H))
        self.assertFalse(_marker_found(old, 0, 60))

    def test_centred_window_also_works(self):
        # Fenster mittig im Root-Bild: Extraktion folgt dem
        # Rechteck, nicht einer festen Annahme ueber die Lage.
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
    def test_nonblack_min_stays_60(self):
        # 306-menu darf die Pruefgrenze nicht absenken.
        self.assertEqual(qa.NONBLACK_MIN, 60.0)

    def test_dark_menu_still_fails_nonblack(self):
        # Kein Aufhellen: Ein dunkles Menuebild (Panel-Fuellung
        # (8,11,16) <= Schwelle 16) bleibt unter 60 % nicht-schwarz
        # und faellt die Pruefung ehrlich durch.
        if Image is None:
            self.skipTest("Pillow fehlt")
        img = Image.new("RGB", (qa.GAME_W, qa.GAME_H), (8, 11, 16))
        self.assertLess(qa.nonblack_percent(img), qa.NONBLACK_MIN)


@needs_pil
class ShotExtractionTest(unittest.TestCase):
    """LiveRun.shot: Root-Bild -> Fensterausschnitt, _full bleibt."""

    def _run_shot(self, fake_xd):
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
                self.assertTrue(run.shot("menu"))
            with Image.open(os.path.join(tmp, "menu.png")) as shot_img:
                shot_img.load()
                size = shot_img.size
                marker = bool(_marker_found(shot_img, 0, 60))
            full_path = os.path.join(tmp, "menu_full.png")
            full_size = None
            if os.path.exists(full_path):
                with Image.open(full_path) as full_img:
                    full_img.load()
                    full_size = full_img.size
            return size, full_size, marker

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

        size, full_size, marker = self._run_shot(fake_xd)
        self.assertEqual(size, (qa.GAME_W, qa.GAME_H))
        self.assertEqual(full_size, (800, 600))  # Root-Evidenz bleibt
        self.assertTrue(marker)  # Titelzeile nicht abgeschnitten

    def test_shot_without_geometry_keeps_root(self):
        def fake_xd(self, *argv):
            return ""

        size, full_size, _marker = self._run_shot(fake_xd)
        # Fallback: Root-Bild unveraendert, analyze_images schneidet
        # spaeter wie bisher per crop_game_area zu.
        self.assertEqual(size, (800, 600))
        self.assertIsNone(full_size)


if __name__ == "__main__":
    unittest.main(verbosity=2)

"""Isolierte Tests fuer den 298-qa-clean Cleanup beider QA-Tools
(visual + night, kein echter Emulator).

Start:  python tests/test_qa_cleanup.py     (aus poc-ps2/)
        python -m pytest tests/test_qa_cleanup.py  (falls pytest da ist)

Alle Verzeichnisse liegen unter tests/_work/<testname>/ und alle
Dummy-Prozesse werden von diesem Test selbst gestartet/beendet.
Echte pcsx2-qa-<pid>-Ordner in %TEMP% werden nie angefasst:
prepare_isolated_home laeuft gegen ein gemocktes
tempfile.gettempdir() (= isolierte Testwurzel), Subprozess-Laeufe
bekommen TEMP/TMP auf die isolierte Wurzel gesetzt.
"""
import importlib.util
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

PATCH_ROOT = Path(__file__).resolve().parents[1]
TOOL_PATH = PATCH_ROOT / "tools" / "qa_iso_visual_proof.py"
NIGHT_TOOL_PATH = PATCH_ROOT / "tools" / "qa_iso_night_proof.py"
WORK_ROOT = Path(__file__).resolve().parent / "_work"


def load_tool():
    spec = importlib.util.spec_from_file_location(
        "qa_iso_visual_proof_under_test", TOOL_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def load_night_tool():
    spec = importlib.util.spec_from_file_location(
        "qa_iso_night_proof_under_test", NIGHT_TOOL_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


TOOL = load_tool()
NIGHT_TOOL = load_night_tool()


class ExitedProc:
    def poll(self):
        return 0


class RunningProc:
    def poll(self):
        return None


class BrokenProc:
    def poll(self):
        raise RuntimeError("poll boom")


class CleanupUnitTests(unittest.TestCase):
    def setUp(self):
        self.assertTrue(str(WORK_ROOT.resolve()).startswith(
            str(PATCH_ROOT.resolve())))
        self.root = WORK_ROOT / self._testMethodName
        if self.root.exists():
            shutil.rmtree(self.root)
        self.root.mkdir(parents=True)
        self._patcher = mock.patch.object(
            TOOL.tempfile, "gettempdir", lambda: str(self.root))
        self._patcher.start()

    def tearDown(self):
        self._patcher.stop()
        if self.root.exists():
            shutil.rmtree(self.root)

    def prepare(self, pid=424242):
        return TOOL.prepare_isolated_home(pid, None, None)

    def test_prepare_writes_marker_for_fresh_dir(self):
        home = Path(self.prepare())
        marker = json.loads((home / TOOL.QA_CLEANUP_MARKER).read_text())
        self.assertEqual(marker["pid"], 424242)
        self.assertEqual(marker["tool"], "qa_iso_visual_proof")
        self.assertTrue(marker["token"])

    def test_owned_removed_after_exited_proc(self):
        home = self.prepare()
        status = TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(status, "removed")
        self.assertFalse(Path(home).exists())
        again = TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(again, "skipped:not_owned")

    def test_owned_removed_when_no_proc_started(self):
        home = self.prepare()
        status = TOOL.cleanup_isolated_home(home, proc=None)
        self.assertEqual(status, "removed")
        self.assertFalse(Path(home).exists())

    def test_owned_kept_while_emulator_running(self):
        home = self.prepare()
        status = TOOL.cleanup_isolated_home(home, proc=RunningProc())
        self.assertEqual(status, "skipped:emulator_running")
        self.assertTrue(Path(home).exists())

    def test_broken_poll_fail_closed(self):
        home = self.prepare()
        status = TOOL.cleanup_isolated_home(home, proc=BrokenProc())
        self.assertEqual(status, "skipped:emulator_running")
        self.assertTrue(Path(home).exists())

    def test_foreign_dir_not_owned(self):
        foreign = self.root / "pcsx2-qa-987654"
        foreign.mkdir()
        (foreign / "sentinel.txt").write_text("fremd")
        status = TOOL.cleanup_isolated_home(
            str(foreign), proc=ExitedProc())
        self.assertEqual(status, "skipped:not_owned")
        self.assertEqual((foreign / "sentinel.txt").read_text(), "fremd")

    def test_pre_existing_dir_never_removed(self):
        pre = self.root / "pcsx2-qa-434343"
        pre.mkdir()
        (pre / "sentinel.txt").write_text("vorher da")
        home = self.prepare(pid=434343)
        self.assertEqual(Path(home), pre)
        self.assertFalse((pre / TOOL.QA_CLEANUP_MARKER).exists())
        status = TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(status, "skipped:pre_existing")
        self.assertEqual((pre / "sentinel.txt").read_text(), "vorher da")

    def test_evidence_dir_preserved(self):
        home = self.prepare()
        out_dir = self.root / "out"
        out_dir.mkdir()
        (out_dir / "qa_result.json").write_text("{}")
        (out_dir / "menu.png").write_bytes(b"png")
        guarded = TOOL.cleanup_isolated_home(
            home, proc=ExitedProc(), preserve_dirs=(home,))
        self.assertEqual(guarded, "skipped:evidence_dir")
        self.assertTrue(Path(home).exists())
        status = TOOL.cleanup_isolated_home(
            home, proc=ExitedProc(), preserve_dirs=(str(out_dir),))
        self.assertEqual(status, "removed")
        self.assertFalse(Path(home).exists())
        self.assertEqual((out_dir / "qa_result.json").read_text(), "{}")
        self.assertTrue((out_dir / "menu.png").exists())

    def test_keep_requested(self):
        home = self.prepare()
        status = TOOL.cleanup_isolated_home(
            home, proc=ExitedProc(), keep=True)
        self.assertEqual(status, "kept:keep_requested")
        self.assertTrue(Path(home).exists())

    def test_tampered_marker_refused(self):
        home = Path(self.prepare())
        marker_path = home / TOOL.QA_CLEANUP_MARKER
        data = json.loads(marker_path.read_text())
        data["token"] = "gefaelscht"
        marker_path.write_text(json.dumps(data))
        status = TOOL.cleanup_isolated_home(str(home), proc=ExitedProc())
        self.assertEqual(status, "skipped:marker_mismatch")
        self.assertTrue(home.exists())

    def test_wrong_name_and_wrong_root_refused(self):
        home = self.prepare()
        other = self.root / "not-qa"
        other.mkdir()
        self.assertEqual(
            TOOL.cleanup_isolated_home(str(other), proc=ExitedProc()),
            "skipped:not_isolated_home")
        self.assertTrue(other.exists())
        self.assertEqual(
            TOOL.cleanup_isolated_home(
                home, proc=ExitedProc(),
                temp_root=str(self.root / "anderswo")),
            "skipped:not_isolated_home")
        self.assertTrue(Path(home).exists())

    def test_symlink_home_refused(self):
        home = Path(self.prepare())
        link = self.root / "pcsx2-qa-555555"
        try:
            os.symlink(home, link, target_is_directory=True)
        except (OSError, NotImplementedError) as exc:
            self.skipTest("Symlink nicht moeglich: %s" % exc)
        status = TOOL.cleanup_isolated_home(str(link), proc=ExitedProc())
        self.assertEqual(status, "skipped:symlink")
        self.assertTrue(home.exists())
        self.assertTrue(link.is_symlink())

    def test_real_dummy_process_lifecycle(self):
        home = self.prepare()
        dummy = subprocess.Popen(
            [sys.executable, "-c", "import time; time.sleep(60)"])
        try:
            status = TOOL.cleanup_isolated_home(home, proc=dummy)
            self.assertEqual(status, "skipped:emulator_running")
            self.assertTrue(Path(home).exists())
        finally:
            dummy.terminate()
            dummy.wait(timeout=10)
        status = TOOL.cleanup_isolated_home(home, proc=dummy)
        self.assertEqual(status, "removed")
        self.assertFalse(Path(home).exists())


class CleanupIntegrationTests(unittest.TestCase):
    """Gepatchtes Tool als Subprozess (nur --dry-run/--self-test)."""

    def setUp(self):
        self.assertTrue(str(WORK_ROOT.resolve()).startswith(
            str(PATCH_ROOT.resolve())))
        self.root = WORK_ROOT / self._testMethodName
        if self.root.exists():
            shutil.rmtree(self.root)
        self.tmp_root = self.root / "tmp"
        self.out_dir = self.root / "out"
        self.tmp_root.mkdir(parents=True)
        self.out_dir.mkdir(parents=True)

    def tearDown(self):
        if self.root.exists():
            shutil.rmtree(self.root)

    def run_tool(self, extra_args):
        env = dict(os.environ)
        env["TEMP"] = str(self.tmp_root)
        env["TMP"] = str(self.tmp_root)
        env.pop("TMPDIR", None)
        return subprocess.run(
            [sys.executable, str(TOOL_PATH)] + extra_args,
            capture_output=True, text=True, timeout=120, env=env)

    def leftovers(self):
        return sorted(self.tmp_root.glob("pcsx2-qa-*"))

    def test_dry_run_removes_own_home_preserves_result(self):
        foreign = self.tmp_root / "pcsx2-qa-999999"
        foreign.mkdir()
        (foreign / "sentinel.txt").write_text("fremd")
        run = self.run_tool([
            "--dry-run", "--iso", "dummy.iso",
            "--out-dir", str(self.out_dir)])
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("status=removed", run.stdout)
        result = json.loads((self.out_dir / "qa_result.json").read_text())
        self.assertEqual(result["verdict"], "DRY_RUN")
        self.assertEqual(result["isolated_home_cleanup"], "removed")
        self.assertEqual(self.leftovers(), [foreign])
        self.assertEqual((foreign / "sentinel.txt").read_text(), "fremd")

    def test_dry_run_keep_flag_preserves_home(self):
        run = self.run_tool([
            "--dry-run", "--iso", "dummy.iso", "--keep-isolated-home",
            "--out-dir", str(self.out_dir)])
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        result = json.loads((self.out_dir / "qa_result.json").read_text())
        self.assertEqual(
            result["isolated_home_cleanup"], "kept:keep_requested")
        self.assertEqual(len(self.leftovers()), 1)
        self.assertTrue(
            (self.leftovers()[0] / TOOL.QA_CLEANUP_MARKER).exists())

    def test_self_test_removes_own_home_preserves_evidence(self):
        try:
            import PIL  # noqa: F401
        except ImportError:
            self.skipTest("Pillow fehlt")
        run = self.run_tool([
            "--self-test", "--out-dir", str(self.out_dir)])
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("QA_CLEANUP", run.stdout)
        self.assertIn("status=removed", run.stdout)
        self.assertEqual(self.leftovers(), [])
        self.assertTrue((self.out_dir / "qa_result.json").exists())
        for name in ("menu", "ingame", "outdoor", "worldmap"):
            self.assertTrue((self.out_dir / (name + ".png")).exists(), name)


class NightCleanupUnitTests(unittest.TestCase):
    """Derselbe Cleanup-Vertrag im Night-Tool (298, manuell vereint)."""

    def setUp(self):
        self.assertTrue(str(WORK_ROOT.resolve()).startswith(
            str(PATCH_ROOT.resolve())))
        self.root = WORK_ROOT / ("night_" + self._testMethodName)
        if self.root.exists():
            shutil.rmtree(self.root)
        self.root.mkdir(parents=True)
        self._patcher = mock.patch.object(
            NIGHT_TOOL.tempfile, "gettempdir", lambda: str(self.root))
        self._patcher.start()

    def tearDown(self):
        self._patcher.stop()
        if self.root.exists():
            shutil.rmtree(self.root)

    def prepare(self, pid=515151):
        return NIGHT_TOOL.prepare_isolated_home(pid, None, None)

    def test_prepare_writes_marker_for_fresh_dir(self):
        home = Path(self.prepare())
        marker = json.loads(
            (home / NIGHT_TOOL.QA_CLEANUP_MARKER).read_text())
        self.assertEqual(marker["pid"], 515151)
        self.assertEqual(marker["tool"], "qa_iso_night_proof")
        self.assertTrue(marker["token"])

    def test_owned_removed_after_exited_proc(self):
        home = self.prepare()
        status = NIGHT_TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(status, "removed")
        self.assertFalse(Path(home).exists())
        again = NIGHT_TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(again, "skipped:not_owned")

    def test_owned_kept_while_emulator_running(self):
        home = self.prepare()
        status = NIGHT_TOOL.cleanup_isolated_home(
            home, proc=RunningProc())
        self.assertEqual(status, "skipped:emulator_running")
        self.assertTrue(Path(home).exists())

    def test_broken_poll_fail_closed(self):
        home = self.prepare()
        status = NIGHT_TOOL.cleanup_isolated_home(home, proc=BrokenProc())
        self.assertEqual(status, "skipped:emulator_running")
        self.assertTrue(Path(home).exists())

    def test_pre_existing_dir_never_removed(self):
        pre = self.root / "pcsx2-qa-616161"
        pre.mkdir()
        (pre / "sentinel.txt").write_text("vorher da")
        home = self.prepare(pid=616161)
        self.assertEqual(Path(home), pre)
        self.assertFalse((pre / NIGHT_TOOL.QA_CLEANUP_MARKER).exists())
        status = NIGHT_TOOL.cleanup_isolated_home(home, proc=ExitedProc())
        self.assertEqual(status, "skipped:pre_existing")
        self.assertEqual((pre / "sentinel.txt").read_text(), "vorher da")

    def test_keep_requested(self):
        home = self.prepare()
        status = NIGHT_TOOL.cleanup_isolated_home(
            home, proc=ExitedProc(), keep=True)
        self.assertEqual(status, "kept:keep_requested")
        self.assertTrue(Path(home).exists())


class NightCleanupIntegrationTests(unittest.TestCase):
    """Night-Tool als Subprozess (nur --self-test, synthetisch)."""

    def setUp(self):
        self.assertTrue(str(WORK_ROOT.resolve()).startswith(
            str(PATCH_ROOT.resolve())))
        self.root = WORK_ROOT / ("night_" + self._testMethodName)
        if self.root.exists():
            shutil.rmtree(self.root)
        self.tmp_root = self.root / "tmp"
        self.out_dir = self.root / "out"
        self.tmp_root.mkdir(parents=True)
        self.out_dir.mkdir(parents=True)

    def tearDown(self):
        if self.root.exists():
            shutil.rmtree(self.root)

    def run_night_tool(self, extra_args):
        env = dict(os.environ)
        env["TEMP"] = str(self.tmp_root)
        env["TMP"] = str(self.tmp_root)
        env.pop("TMPDIR", None)
        return subprocess.run(
            [sys.executable, str(NIGHT_TOOL_PATH)] + extra_args,
            capture_output=True, text=True, timeout=120, env=env)

    def leftovers(self):
        return sorted(self.tmp_root.glob("pcsx2-qa-*"))

    def test_self_test_removes_own_home_preserves_evidence(self):
        try:
            import PIL  # noqa: F401
        except ImportError:
            self.skipTest("Pillow fehlt")
        foreign = self.tmp_root / "pcsx2-qa-999998"
        foreign.mkdir()
        (foreign / "sentinel.txt").write_text("fremd")
        run = self.run_night_tool([
            "--self-test", "--out-dir", str(self.out_dir)])
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("QA_CLEANUP", run.stdout)
        self.assertIn("status=removed", run.stdout)
        self.assertEqual(self.leftovers(), [foreign])
        self.assertEqual((foreign / "sentinel.txt").read_text(), "fremd")
        self.assertTrue((self.out_dir / "qa_result.json").exists())
        self.assertTrue((self.out_dir / "qa_night_report.json").exists())

    def test_self_test_keep_flag_preserves_home(self):
        try:
            import PIL  # noqa: F401
        except ImportError:
            self.skipTest("Pillow fehlt")
        run = self.run_night_tool([
            "--self-test", "--keep-isolated-home",
            "--out-dir", str(self.out_dir)])
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertIn("status=kept:keep_requested", run.stdout)
        self.assertEqual(len(self.leftovers()), 1)
        self.assertTrue(
            (self.leftovers()[0] / NIGHT_TOOL.QA_CLEANUP_MARKER).exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)

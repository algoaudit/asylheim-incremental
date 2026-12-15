#!/usr/bin/env python3
"""Automated pad playtest for the PS2 disc (Asylheim-Incremental).

Starts the ISO in PCSX2 with an isolated profile on its own Xvfb
display, drives the game with keyboard-to-pad input via xdotool and
verifies real gameplay from the guest log (player moved / pitch,
station channel, caregiver hire, upgrade, village buys, complaint
banner) plus screenshots.

Keyboard->pad map (PCSX2 profile):
  D-pad Up/Down/Left/Right  = arrow keys
  L stick up/down/left/right = W / S / A / D
  R stick up/down/left/right = T / G / F / H
  CROSS=K  SQUARE=J  CIRCLE=L  TRIANGLE=I  L1=Q  L2=1  R1=E  R2=3

Usage: playtest_pad.py [iso] [max_seconds]
Default ISO is ../poc_ps2.iso relative to this file.
Outputs (default /var/tmp/qa-playtest): qa_01..qa_04 PNGs,
emulog.txt, pcsx2-stdout.log, qa_report.txt, qa_report.json.
Exit code 0 = PLAYTEST_PASS, 1 = PLAYTEST_FAIL.
All processes started here are terminated in a finally block.
"""
import argparse
import hashlib
import json
import math
import os
import re
import shutil
import subprocess
import sys
import time

BIN = "/tmp/squashfs-root/usr/bin/pcsx2-qt"
SRC_HOME = "/tmp/poc-ps2-verify-home"
ALL_KEYS = ["Up", "Down", "Left", "Right", "w", "a", "s", "d",
            "t", "g", "f", "h", "k", "j", "l", "i", "q", "1", "e", "3"]
EXC_RE = re.compile(
    r"exception occurred|EPC=|BadVaddr|TLB miss|TLB refill|address error|"
    r"bus error|invalid fetch|unmapped|R5900 Exception|EE exception|"
    r"reserved instruction", re.I)


def norm_angle(a):
    return (a + math.pi) % (2 * math.pi) - math.pi


class QA:
    def __init__(self, iso, home, outdir, dispnum, max_seconds):
        self.iso = iso
        self.home = home
        self.outdir = outdir
        self.dispnum = dispnum
        self.display = "localhost:%d" % dispnum
        self.max_seconds = max_seconds
        self.env = {}
        self.proc = None
        self.xvfb = None
        self.stdout_fh = None
        self.t0 = time.time()
        self.held = set()
        self.checks = []          # dicts: name, status PASS/FAIL/SKIP, detail
        self.bugs = []
        self.complaint_seen = 0   # generations handled
        self.complaint_shot = False
        self.in_complaint = False
        self.caregiver_hired = False
        self.boot_ok = False

    # ---------------- logging / report ----------------
    def say(self, *a):
        print(*a, flush=True)

    def record(self, name, ok, detail=""):
        if ok is None:
            status = "SKIP"
        elif ok:
            status = "PASS"
        else:
            status = "FAIL"
            if detail:
                self.bugs.append("%s: %s" % (name, detail))
        self.checks.append({"name": name, "status": status, "detail": detail})
        self.say("CHECK %s %s %s" % (name, status, detail))

    def bug(self, text):
        self.bugs.append(text)
        self.say("BUG %s" % text)

    @property
    def log_path(self):
        return self.home + "/.config/PCSX2/logs/emulog.txt"

    def log_text(self):
        try:
            with open(self.log_path, "rb") as fh:
                return fh.read().decode(errors="replace").replace("\x00", "")
        except Exception:
            return ""

    def count(self, marker, text=None):
        return (self.log_text() if text is None else text).count(marker)

    def moved(self):
        out = []
        for ln in self.log_text().splitlines():
            m = re.search(r"player moved x=(-?[\d.]+) y=(-?[\d.]+) "
                          r"yaw=(-?[\d.]+) pitch=(-?[\d.]+)", ln)
            if m:
                out.append(tuple(float(v) for v in m.groups()))
        return out

    def pitches(self):
        return [(float(a), float(b), float(c), float(d)) for a, b, c, d in
                re.findall(r"player pitch=(-?\d+\.\d+) x=(-?\d+\.\d+) "
                           r"y=(-?\d+\.\d+) yaw=(-?\d+\.\d+)", self.log_text())]

    def last_pos(self):
        mv = self.moved()
        return mv[-1] if mv else None

    def frame_stats(self, text=None):
        rows = re.findall(r"frame (\d+) tris=(\d+) dropped=(\d+) boxes=(\d+) "
                          r"pkt=(\d+) pkdrop=(\d+)", text or self.log_text())
        if not rows:
            return None
        return {"max_frame": max(int(r[0]) for r in rows),
                "max_dropped": max(int(r[2]) for r in rows),
                "max_pkt": max(int(r[4]) for r in rows),
                "sum_pkdrop": sum(int(r[5]) for r in rows),
                "lines": len(rows)}

    def money_lines(self):
        out = []
        for ln in self.log_text().splitlines():
            m = re.search(r"(caregiver hired|upgrade bought|village buy|"
                          r"mission done|tageskreis .*done=|complaint "
                          r"(answered|paid|assign)|credit booked|"
                          r"bank credit hired)[^\n]*geld=(\d+)", ln)
            if m:
                out.append((m.group(1), int(m.group(2)), ln.strip()[-160:]))
        return out

    # ---------------- process / window helpers ----------------
    def prepare_home(self):
        ini_dst = self.home + "/.config/PCSX2/inis"
        ini_src = SRC_HOME + "/.config/PCSX2/inis"
        bios_dst = self.home + "/.config/PCSX2/bios"
        bios_src = SRC_HOME + "/.config/PCSX2/bios"
        if not os.path.isfile(ini_dst + "/PCSX2.ini") and os.path.isdir(ini_src):
            shutil.copytree(ini_src, ini_dst, dirs_exist_ok=True)
        if not os.path.isdir(bios_dst) and os.path.isdir(bios_src) \
                and os.listdir(bios_src):
            shutil.copytree(bios_src, bios_dst, dirs_exist_ok=True)
        os.makedirs(os.path.dirname(self.log_path), exist_ok=True)
        try:
            os.unlink(self.log_path)
        except FileNotFoundError:
            pass

    def start(self):
        self.prepare_home()
        env = dict(os.environ)
        env.update({
            "HOME": self.home, "DISPLAY": self.display,
            "QT_QPA_PLATFORM": "xcb", "LIBGL_ALWAYS_SOFTWARE": "1",
            "VK_ICD_FILENAMES": "/usr/share/vulkan/icd.d/lvp_icd.json",
            "LD_LIBRARY_PATH": "/tmp/squashfs-root/usr/lib",
            "QT_PLUGIN_PATH": "/tmp/squashfs-root/usr/lib/qt6/plugins",
            "DBUS_SESSION_BUS_ADDRESS": "unix:path=/tmp/dbus-none",
            "SDL_AUDIODRIVER": "dummy",
        })
        if os.path.exists("/tmp/fakeudev.so"):
            env["LD_PRELOAD"] = "/tmp/fakeudev.so"
        self.env = env
        for stale in ("/tmp/.X%d-lock" % self.dispnum,
                      "/tmp/.X11-unix/X%d" % self.dispnum):
            try:
                os.unlink(stale)
            except FileNotFoundError:
                pass
        self.xvfb = subprocess.Popen(
            ["Xvfb", ":%d" % self.dispnum, "-screen", "0", "1280x800x24",
             "-listen", "tcp", "-ac"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(2)
        self.stdout_fh = open(os.path.join(self.outdir, "pcsx2-stdout.log"), "wb")
        self.proc = subprocess.Popen(
            [BIN, self.iso], stdout=self.stdout_fh,
            stderr=subprocess.STDOUT, env=self.env,
            cwd="/tmp/squashfs-root", start_new_session=True)
        self.say("START pcsx2 pid=%d xvfb pid=%d iso=%s display=%s"
                 % (self.proc.pid, self.xvfb.pid, self.iso, self.display))

    def cleanup(self):
        # Release every pad key first so nothing stays held in the guest.
        try:
            self.release_all()
        except Exception:
            pass
        close_s = -1.0
        if self.proc is not None and self.proc.poll() is None:
            ts = time.time()
            try:
                os.killpg(self.proc.pid, 15)
            except (ProcessLookupError, PermissionError):
                self.proc.terminate()
            try:
                self.proc.wait(timeout=15)
                close_s = time.time() - ts
            except subprocess.TimeoutExpired:
                try:
                    os.killpg(self.proc.pid, 9)
                except (ProcessLookupError, PermissionError):
                    self.proc.kill()
                self.proc.wait(timeout=10)
                close_s = -2.0
        if self.stdout_fh is not None:
            try:
                self.stdout_fh.close()
            except Exception:
                pass
        if self.xvfb is not None:
            self.xvfb.terminate()
            try:
                self.xvfb.wait(timeout=5)
            except Exception:
                self.xvfb.kill()
                try:
                    self.xvfb.wait(timeout=5)
                except Exception:
                    pass
        for stale in ("/tmp/.X%d-lock" % self.dispnum,
                      "/tmp/.X11-unix/X%d" % self.dispnum):
            try:
                os.unlink(stale)
            except FileNotFoundError:
                pass
        self.say("CLEANUP pcsx2_rc=%s xvfb_rc=%s close_s=%.2f"
                 % (self.proc.poll() if self.proc else None,
                    self.xvfb.poll() if self.xvfb else None, close_s))
        return close_s

    def xd(self, *args):
        try:
            r = subprocess.run(["xdotool"] + list(args), env=self.env,
                             capture_output=True, text=True, timeout=10)
            return r.stdout or ""
        except Exception:
            return ""

    def focus_game(self):
        out = self.xd("search", "--onlyvisible", ".")
        wids = []
        for w in out.split():
            if not w.isdigit():
                continue
            nm = self.xd("getwindowname", w).strip().lower()
            if "pcsx2" in nm or "sles" in nm or "exkremente" in nm or "[" in nm \
                    or "poc_ps2" in nm:
                wids.append(w)
        for w in wids:
            self.xd("windowfocus", "--sync", w)
            self.xd("windowactivate", "--sync", w)
        time.sleep(0.25)
        return wids

    def key_down(self, k):
        self.xd("keydown", k)
        self.held.add(k)

    def key_up(self, k):
        self.xd("keyup", k)
        self.held.discard(k)

    def release_all(self):
        for k in list(self.held) + list(ALL_KEYS):
            self.xd("keyup", k)
        self.held.clear()

    def tap(self, k, hold=0.35):
        self.focus_game()
        self.key_down(k)
        time.sleep(hold)
        self.key_up(k)
        self.say("TAP %s" % k)

    def hold(self, k, secs):
        self.focus_game()
        self.key_down(k)
        time.sleep(secs)
        self.key_up(k)

    def shot(self, name):
        path = os.path.join(self.outdir, name)
        try:
            r = subprocess.run(["import", "-window", "root", "-silent", path],
                               env=self.env, stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL, timeout=20)
            size = os.path.getsize(path) if os.path.exists(path) else -1
            self.say("SHOT %s rc=%d size=%d" % (name, r.returncode, size))
            return size > 1000
        except Exception as exc:
            self.say("SHOT %s failed %r" % (name, exc))
            return False

    # ---------------- waiting / modal service ----------------
    def time_left(self):
        return self.max_seconds - (time.time() - self.t0)

    def wait_until(self, cond, timeout, label, service=True):
        deadline = time.time() + min(timeout, max(0.0, self.time_left()))
        while time.time() < deadline:
            if cond():
                self.say("REACHED %s" % label)
                return True
            if self.proc.poll() is not None:
                self.say("PROC_ENDED %s rc=%s" % (label, self.proc.poll()))
                return False
            if service:
                self.service_tax()
            time.sleep(0.4)
        self.say("TIMEOUT %s" % label)
        return False

    def service_tax(self):
        """Confirm a pending tax-audit modal with CROSS, if any."""
        audits = self.count("tax audit week=")
        issued = self.count("tax week issued")
        if audits > issued and not self.in_complaint:
            self.say("TAX_MODAL audits=%d issued=%d -> CROSS" % (audits, issued))
            confirmed_before = self.count("message confirmed")
            self.tap("k", 0.4)
            self.wait_until(lambda: self.count("tax week issued") > issued
                            or self.count("message confirmed")
                            > confirmed_before,
                            10, "tax issued", service=False)
            return True
        return False

    def service_complaints(self):
        if self.in_complaint:
            return
        gen = self.count("complaint resident=")
        if gen > self.complaint_seen:
            self.in_complaint = True
            try:
                self.handle_complaint(gen)
            finally:
                self.in_complaint = False
                self.complaint_seen = gen

    def complaint_resolved_count(self):
        return (self.count("complaint answered") + self.count("complaint paid")
                + self.count("complaint assign resident="))

    def handle_complaint(self, gen):
        """Scenario f: banner visible, walking must keep working, key resolves."""
        self.release_all()
        self.service_tax()
        banners = self.count("complaint banner resident=")
        self.say("COMPLAINT gen=%d banners=%d resolved=%d"
                 % (gen, banners, self.complaint_resolved_count()))
        if not self.complaint_shot:
            self.complaint_shot = self.shot("qa_04_complaint.png")
        # Movement probe while the banner is open (non-blocking check).
        before = self.last_pos()
        n_before = len(self.moved())
        self.hold("w", 1.2)
        ok_move = self.wait_until(lambda: len(self.moved()) > n_before,
                                  4, "moved while banner", service=False)
        after = self.last_pos()
        delta = None
        if before and after:
            delta = abs(after[0] - before[0]) + abs(after[1] - before[1])
        if not ok_move or delta is None or delta < 0.8:
            # Fallback probe: strafe, in case forward faces a wall.
            self.hold("d", 1.0)
            ok_move = self.wait_until(lambda: len(self.moved()) > n_before,
                                      4, "moved strafe while banner",
                                      service=False)
            after = self.last_pos()
            if before and after:
                delta = abs(after[0] - before[0]) + abs(after[1] - before[1])
        move_ok = bool(ok_move and delta is not None and delta >= 0.8)
        self.record("f_complaint_walk_%d" % gen, move_ok,
                    "banner gen=%d moved_delta=%.2f before=%s after=%s"
                    % (gen, delta or -1, before, after))
        # Resolve with a key: L1 assigns from anywhere (needs a hired
        # caregiver); otherwise hire with L2 first, then L1 again.
        resolved_before = self.complaint_resolved_count()
        how = None
        for key, label in (("q", "L1 assign"), ("1", "L2 hire")):
            self.tap(key, 0.4)
            if label == "L2 hire":
                self.wait_until(lambda: self.count("caregiver hired") > 0,
                                6, "hire for complaint", service=False)
                self.caregiver_hired = True
                self.tap("q", 0.4)
                how = "L2+L1"
            else:
                how = label
            if self.wait_until(lambda: self.complaint_resolved_count()
                               > resolved_before, 6, "complaint resolved",
                               service=False):
                break
            self.say("COMPLAINT resolve via %s did not close it" % how)
        else:
            self.tap("k", 0.4)  # CROSS answer only works near the resident
            self.wait_until(lambda: self.complaint_resolved_count()
                            > resolved_before, 5, "complaint cross",
                            service=False)
            how = (how or "?") + "+CROSS"
        resolved = self.complaint_resolved_count() > resolved_before
        self.record("f_complaint_resolve_%d" % gen, resolved,
                    "gen=%d via=%s resolved_count=%d"
                    % (gen, how, self.complaint_resolved_count()))
        if not move_ok:
            self.bug("complaint banner blocks walking (gen=%d, delta=%s)"
                     % (gen, delta))

    # ---------------- navigation ----------------
    def goto(self, gx, gy, tol=0.55, timeout=45, label="goto"):
        deadline = time.time() + timeout
        recoveries = 0
        best = 1e18
        best_at = time.time()
        while time.time() < deadline and time.time() - self.t0 < self.max_seconds:
            if self.proc.poll() is not None:
                self.say("GOTO %s proc ended" % label)
                return False
            self.service_tax()
            self.service_complaints()
            p = self.last_pos()
            if p is None:
                self.hold("w", 0.8)
                continue
            x, y, yaw = p[0], p[1], p[2]
            dist = math.hypot(gx - x, gy - y)
            if dist < best - 0.3:
                best, best_at = dist, time.time()
            if dist <= tol:
                self.say("GOTO %s reached (%.2f,%.2f) dist=%.2f"
                         % (label, x, y, dist))
                return True
            # Stuck recovery: back off + strafe, then re-steer.
            if time.time() - best_at > 6.0 and dist > tol:
                recoveries += 1
                self.bug("stuck navigating to %s (%.1f,%.1f) at (%.2f,%.2f) "
                         "dist=%.2f recovery=%d"
                         % (label, gx, gy, x, y, dist, recoveries))
                self.hold("s", 0.8)
                self.hold("d" if recoveries % 2 else "a", 0.7)
                best, best_at = 1e18, time.time()
                if recoveries >= 3:
                    self.say("GOTO %s giving up after %d recoveries"
                             % (label, recoveries))
                    return False
                continue
            want = math.atan2(gy - y, gx - x)
            err = norm_angle(want - yaw)
            slice_s = 0.55 if dist > 1.4 else 0.28
            if abs(err) > 0.32:
                dur = min(0.55, max(0.10, abs(err) / 2.3 * 0.85))
                self.hold("Left" if err > 0 else "Right", dur)
            elif abs(err) > 0.12:
                self.hold("Left" if err > 0 else "Right", 0.14)
            else:
                self.hold("w", slice_s)
            time.sleep(0.15)
        p = self.last_pos()
        self.say("GOTO %s TIMEOUT last=%s target=(%.1f,%.1f)"
                 % (label, p, gx, gy))
        return False

    def goto_route(self, points, label, tol=0.6, timeout_each=45):
        ok_all = True
        for i, (x, y) in enumerate(points):
            ok = self.goto(x, y, tol=tol, timeout=timeout_each,
                           label="%s[%d]" % (label, i))
            ok_all = ok_all and ok
            if not ok:
                self.bug("route %s failed at waypoint %d (%.1f,%.1f)"
                         % (label, i, x, y))
                # Keep trying later waypoints from wherever we are.
        return ok_all

    def wait_new_moved(self, n_before, timeout=5):
        return self.wait_until(lambda: len(self.moved()) > n_before,
                               timeout, "new moved line", service=False)

    # ---------------- scenario a: start ----------------
    def scenario_boot(self):
        self.boot_ok = self.wait_until(
            lambda: "frame 0" in self.log_text()
            and "pad_direct ready" in self.log_text(),
            120, "boot frame0+pad")
        text = self.log_text()
        time.sleep(2)
        self.focus_game()
        shot_ok = self.shot("qa_01_start.png")
        self.record("a_screenshot_start", shot_ok, "qa_01_start.png")
        cdrom = "ELF Loading: cdrom0" in text
        self.record("a_boot_cdrom0", cdrom,
                    "ELF Loading cdrom0 present=%s" % cdrom)
        self.record("a_pad_direct_ready", "pad_direct ready" in text, "")
        lua_lines = [ln for ln in text.splitlines() if "lua script ready" in ln]
        lua_ok = any("SCRIPTS.LUA" in ln for ln in lua_lines)
        self.record("a_scripts_lua", lua_ok,
                    lua_lines[-1].strip()[-160:] if lua_lines else "no lua line")
        frame0 = re.search(r"frame 0 tris=\d+ dropped=(\d+)", text) is not None
        self.record("a_frame0", frame0 and self.boot_ok, "")
        fs = self.frame_stats(text)
        drops_ok = fs is not None and fs["max_dropped"] == 0
        self.record("a_zero_drops_start", drops_ok,
                    "stats=%s" % fs)
        exc = EXC_RE.search(text)
        self.record("a_no_exception_start", exc is None,
                    exc.group(0) if exc else "")
        wvm = [ln.strip()[-160:] for ln in text.splitlines()
               if "wvm_checks" in ln]
        self.record("a_weapon_visual_checks",
                    any("ok=7/7" in ln for ln in wvm),
                    wvm[-1] if wvm else "no wvm_checks line")
        pak = [ln.strip()[-160:] for ln in text.splitlines()
               if "pak header ok" in ln]
        self.record("a_pak_header_disc",
                    any("tracks=390" in ln for ln in pak),
                    pak[-1] if pak else "no pak header line")
        p = self.last_pos()
        self.say("BOOT last_pos=%s frames=%s" % (p, fs))
        if not self.boot_ok:
            self.bug("boot did not reach frame 0 + pad_direct ready")
            return False
        # Baseline moved line: short forward walk from spawn.
        if p is None:
            n0 = len(self.moved())
            self.hold("w", 1.4)
            self.wait_new_moved(n0, 6)
        return True

    # ---------------- scenario b: movement + camera ----------------
    def move_probe(self, key, secs, axis, sign, name, yaw_ref=None):
        before = self.last_pos()
        n0 = len(self.moved())
        if before is None:
            self.record(name, False, "no baseline position")
            return None
        self.hold(key, secs)
        got = self.wait_new_moved(n0, 5)
        after = self.last_pos()
        if not got or after is None:
            self.record(name, False,
                        "no new moved line key=%s before=%s" % (key, before))
            return after
        d = (after[0] - before[0], after[1] - before[1])
        val = d[axis] * sign
        ok = val > 0.8
        detail = ("key=%s before=(%.2f,%.2f,yaw=%.2f) after=(%.2f,%.2f,yaw=%.2f) "
                  "delta=(%.2f,%.2f)" % (key, before[0], before[1], before[2],
                                         after[0], after[1], after[2], d[0], d[1]))
        if yaw_ref is not None:
            yaw_ok = abs(norm_angle(after[2] - yaw_ref)) < 0.30
            ok = ok and yaw_ok
            detail += " yaw_stable=%s" % yaw_ok
        self.record(name, ok, detail)
        return after

    def scenario_movement(self):
        p0 = self.last_pos()
        yaw0 = p0[2] if p0 else 1.57
        self.move_probe("w", 1.2, 1, +1, "b_forward_W", yaw_ref=yaw0)
        self.service_complaints()
        self.move_probe("s", 0.9, 1, -1, "b_back_S")
        self.service_complaints()
        self.move_probe("d", 1.2, 0, +1, "b_strafe_right_D", yaw_ref=yaw0)
        self.service_complaints()
        self.move_probe("a", 2.0, 0, -1, "b_strafe_left_A")
        # Right stick yaw: turn right (H), confirm via a backward walk
        # (yaw-only turns produce no moved line), then turn back (F).
        before = self.last_pos()
        if before:
            self.hold("h", 0.35)
            time.sleep(0.6)
            n0 = len(self.moved())
            self.hold("s", 0.8)
            self.wait_new_moved(n0, 5)
            after = self.last_pos()
            if after:
                dyaw = norm_angle(after[2] - before[2])
                self.record("b_rightstick_yaw_right_H", dyaw < -0.25,
                            "yaw %.2f -> %.2f (delta %.2f) pos %s->%s"
                            % (before[2], after[2], dyaw, before, after))
                self.hold("f", 0.35)
                time.sleep(0.6)
                n1 = len(self.moved())
                self.hold("s", 0.8)
                self.wait_new_moved(n1, 5)
                after2 = self.last_pos()
                if after2:
                    dyaw2 = norm_angle(after2[2] - after[2])
                    self.record("b_rightstick_yaw_left_F", dyaw2 > 0.25,
                                "yaw %.2f -> %.2f (delta %.2f)"
                                % (after[2], after2[2], dyaw2))
                else:
                    self.record("b_rightstick_yaw_left_F", False,
                                "no moved line after F+S")
            else:
                self.record("b_rightstick_yaw_right_H", False,
                            "no moved line after H+S")
        # Right stick pitch: up to clamp, hold centre (no drift), down.
        base = self.pitches()[-1][0] if self.pitches() else -0.03
        self.focus_game()
        self.key_down("t")
        up_ok = self.wait_until(lambda: self.pitches()
                                and self.pitches()[-1][0] >= 1.05,
                                10, "pitch up", service=False)
        self.key_up("t")
        time.sleep(0.8)
        pk = self.pitches()
        top = pk[-1][0] if pk else base
        self.record("b_pitch_up_T", up_ok and top > base + 0.5,
                    "pitch %.2f -> %.2f" % (base, top))
        n0 = len(self.pitches())
        time.sleep(2.5)
        drift = len(self.pitches()) - n0
        self.record("b_pitch_centre_hold", drift == 0,
                    "new pitch lines while centred=%d (last=%.2f)"
                    % (drift, self.pitches()[-1][0] if self.pitches() else -99))
        self.focus_game()
        self.key_down("g")
        dn_ok = self.wait_until(lambda: self.pitches()
                                and self.pitches()[-1][0] <= -1.05,
                                12, "pitch down", service=False)
        self.key_up("g")
        time.sleep(0.8)
        pk = self.pitches()
        bot = pk[-1][0] if pk else top
        self.record("b_pitch_down_G", dn_ok and bot < top - 0.5,
                    "pitch %.2f -> %.2f min=%.2f max=%.2f"
                    % (top, bot,
                       min(p[0] for p in pk) if pk else 0,
                       max(p[0] for p in pk) if pk else 0))
        # Bring pitch back near centre for the following phases.
        self.hold("t", 0.7)
        time.sleep(0.5)

    # ---------------- scenario c: tageskreis station ----------------
    def scenario_station(self):
        # Station AUFNAHME at (-8,-4.5), trigger radius 2.6 m. The desk
        # obstacle (r=1.7 at the same centre) blocks the middle, so the
        # reachable ring is only ~0.5 m wide: approach point east of it.
        ok_nav = self.goto(-5.7, -4.5, tol=0.5, timeout=50,
                           label="station_approach")
        p = self.last_pos()
        dist = None
        if p:
            dist = math.hypot(p[0] + 8.0, p[1] + 4.5)
        self.record("c_station_reachable", ok_nav and dist is not None
                    and dist < 2.6,
                    "nav_ok=%s pos=%s dist_to_AUFNAHME=%s (trigger<2.6)"
                    % (ok_nav, p, ("%.2f" % dist) if dist else None))
        done_before = self.count("tageskreis AUFNAHME done=")
        self.tap("k", 0.35)  # CROSS starts the 1.2 s channel
        started = self.wait_until(
            lambda: self.count("tageskreis channel start station=AUFNAHME") > 0,
            8, "channel start", service=False)
        self.record("c_channel_start", started, "")
        cancelled = self.count("tageskreis channel cancelled")
        done_ok = self.wait_until(
            lambda: self.count("tageskreis AUFNAHME done=") > done_before,
            15, "station done", service=False)
        self.record("c_station_done_1of6", done_ok,
                    "cancelled_seen=%d pos=%s" % (cancelled, self.last_pos()))
        tag_lines = [ln.strip()[-140:] for ln in self.log_text().splitlines()
                     if "tageskreis AUFNAHME done=" in ln]
        self.say("TAGLINE %s" % (tag_lines[-1] if tag_lines else "none"))
        self.shot("qa_02_station.png")
        return done_ok

    # ---------------- scenario d: caregiver + upgrade ----------------
    def scenario_hire_upgrade(self):
        # L2 hires a caregiver from anywhere (30 EUR, credit if short).
        hired_before = self.count("caregiver hired")
        money_before = self.money_lines()
        self.tap("1", 0.4)  # L2
        hired_ok = self.wait_until(
            lambda: self.count("caregiver hired") > hired_before,
            10, "caregiver hired", service=True)
        if self.count("caregiver hired") > hired_before:
            self.caregiver_hired = True
        hired_lines = [ln.strip()[-160:] for ln in self.log_text().splitlines()
                       if "caregiver hired" in ln]
        self.record("d_caregiver_hire_L2", hired_ok,
                    hired_lines[-1] if hired_lines else "no hire line")
        # TRIANGLE at the registration spot selects an upgrade,
        # CROSS (while armed) buys it.
        p = self.last_pos()
        at_spot = False
        if p:
            d_desk = math.hypot(p[0] + 8.0, p[1] + 4.5)
            d_bench = math.hypot(p[0] - 0.8, p[1] - 5.0)
            at_spot = (d_desk * d_desk < 7.8) or (d_bench * d_bench < 7.8)
        upg_before = self.count("upgrade bought")
        self.tap("i", 0.4)  # TRIANGLE select
        time.sleep(0.5)
        self.tap("k", 0.4)  # CROSS buy (armed 5 s)
        upg_ok = self.wait_until(
            lambda: self.count("upgrade bought") > upg_before,
            10, "upgrade bought", service=True)
        upg_lines = [ln.strip()[-160:] for ln in self.log_text().splitlines()
                     if "upgrade bought" in ln]
        self.record("d_upgrade_triangle_cross", upg_ok,
                    "at_spot=%s pos=%s %s" % (at_spot, p,
                                              upg_lines[-1] if upg_lines else ""))
        money_after = self.money_lines()
        self.say("MONEY before_tail=%s" % (money_before[-2:],))
        self.say("MONEY after_tail=%s" % (money_after[-3:],))
        reacted = (self.count("caregiver hired") > hired_before
                   or self.count("upgrade bought") > upg_before)
        self.record("d_money_reacts", reacted,
                    "hired=%d upgrade=%d credit_lines=%d"
                    % (self.count("caregiver hired"),
                       self.count("upgrade bought"),
                       self.count("credit booked")))

    # ---------------- scenario g: bulli driving + disc radio ----------------
    def pak_tracks(self):
        out = []
        for m in re.finditer(
                r"pak audio track sender=(\d+) idx=(\d+) samples=(\d+)",
                self.log_text()):
            out.append((int(m.group(1)), int(m.group(2)),
                        int(m.group(3))))
        return out

    def scenario_driving_radio(self):
        # Out through the hall door (heim-halle, south gap y=-8.15) and
        # the fence gate (y=-14.5) to the bulli at (-6.5,-15.5).
        route = [(0.0, -5.0), (0.0, -9.5), (0.0, -13.0), (0.0, -16.8),
                 (-4.5, -15.5)]
        ok_nav = self.goto_route(route, "to_bulli", tol=0.65,
                                  timeout_each=40)
        text = self.log_text()
        door_open = "door open building=heim-halle" in text
        door_exit = "door exit building=heim-halle" in text
        self.record("g_door_exit_heim_halle", door_exit and door_open,
                    "door_open=%s door_exit=%s route_ok=%s pos=%s"
                    % (door_open, door_exit, ok_nav, self.last_pos()))
        p = self.last_pos()
        dist_bulli = (math.hypot(p[0] + 6.5, p[1] + 15.5) if p else None)
        near_bulli = bool(p and dist_bulli is not None and dist_bulli < 3.5)
        self.record("g_bulli_reachable", ok_nav and near_bulli,
                    "pos=%s dist_to_bulli=%s"
                    % (p, ("%.2f" % dist_bulli) if dist_bulli is not None
                       else None))
        skip_names = ("g_bulli_enter", "g_radio_sender1_disc",
                      "g_radio_title_change", "g_driving_gas_kmh",
                      "g_bulli_exit")
        if not near_bulli:
            for name in skip_names:
                self.record(name, False, "skipped: bulli not reached")
            return False
        enter_before = self.count("bulli enter tank=")
        self.tap("i", 0.4)  # TRIANGLE = enter bulli
        entered = self.wait_until(
            lambda: self.count("bulli enter tank=") > enter_before,
            10, "bulli entered", service=False)
        self.record("g_bulli_enter", entered,
                    "pos=%s" % (self.last_pos(),))
        if not entered:
            for name in skip_names[1:]:
                self.record(name, False, "skipped: enter failed")
            return False
        tracks_before = len([t for t in self.pak_tracks() if t[0] == 1])
        self.tap("e", 0.4)  # R1 = next sender (0 -> 1)
        got1 = self.wait_until(
            lambda: len([t for t in self.pak_tracks() if t[0] == 1])
            > tracks_before,
            25, "disc track sender=1", service=False)
        s1 = [t for t in self.pak_tracks() if t[0] == 1]
        self.record("g_radio_sender1_disc", got1 and bool(s1),
                    "sender1_tracks=%s" % (s1[-3:],))
        self.tap("e", 0.4)  # R1 = next sender (1 -> 2)
        got2 = self.wait_until(
            lambda: any(t[0] == 2 for t in self.pak_tracks()),
            25, "disc track sender=2", service=False)
        seq = [(t[0], t[1]) for t in self.pak_tracks()]
        changed = bool(got2 and len(set(seq)) >= 2 and seq
                       and seq[-1][0] == 2)
        self.record("g_radio_title_change", changed,
                    "track_sequence=%s" % (seq[-4:],))
        self.shot("qa_05_bulli_radio.png")
        # Gas: CROSS held; the bulli drive log must show kmh > 0.
        drive_before = self.count("bulli drive kmh=")
        self.hold("k", 4.0)
        time.sleep(1.0)
        kmh = [float(v) for v in
               re.findall(r"bulli drive kmh=(\d+)", self.log_text())]
        drove = bool(self.count("bulli drive kmh=") > drive_before
                     and kmh and max(kmh) > 0)
        self.record("g_driving_gas_kmh", drove,
                    "drive_lines=%d max_kmh=%s pos=%s"
                    % (len(kmh), max(kmh) if kmh else None,
                       self.last_pos()))
        exit_before = self.count("bulli exit x=")
        self.tap("i", 0.4)  # TRIANGLE = exit
        exited = self.wait_until(
            lambda: self.count("bulli exit x=") > exit_before,
            10, "bulli exited", service=False)
        self.record("g_bulli_exit", exited,
                    "pos=%s" % (self.last_pos(),))
        # Back inside through gate + hall door for the village phase.
        self.goto_route([(0.0, -16.8), (0.0, -13.0), (0.0, -9.5),
                         (0.0, -5.0)], "back_inside", tol=0.65,
                        timeout_each=40)
        return entered and got1 and changed and drove and exited

    # ---------------- scenario e: village ----------------
    def village_buy_attempt(self, label):
        buys_before = self.count("village buy building=")
        denied_before = self.count("village buy denied")
        self.tap("k", 0.4)  # CROSS = buy at the buy point / talk
        got = self.wait_until(
            lambda: self.count("village buy building=") > buys_before
            or self.count("village buy denied") > denied_before,
            10, "village buy " + label, service=True)
        bought = self.count("village buy building=") > buys_before
        denied = self.count("village buy denied") > denied_before
        lines = [ln.strip()[-180:] for ln in self.log_text().splitlines()
                 if "village buy" in ln]
        self.record("e_buy_" + label, bought,
                    "attempt_done=%s bought=%s denied=%s %s"
                    % (got, bought, denied, lines[-1] if lines else ""))
        return bought

    def scenario_village(self):
        # Out of the hall through the south entrance (gap x -1.7..1.7
        # at y=-8.15), through the fence gate (gap x -2..2 at y=-14.5),
        # down the Torweg to the village road (y=-32).
        route = [(0.0, -5.0), (0.0, -9.5), (0.0, -13.0), (0.0, -17.0),
                 (0.0, -24.0), (0.0, -30.0)]
        self.goto_route(route, "to_village", tol=0.65, timeout_each=40)
        p = self.last_pos()
        road_ok = p is not None and p[1] < -25.0
        self.record("e_village_road_y_lt_minus25", road_ok,
                    "pos=%s (gate/fence line at y=-14.5 must be passed)" % (p,))
        self.shot("qa_03_village.png")
        # Bank: door gap in the north wall (y=-36.5) at x=-19.
        self.goto_route([(-19.0, -34.6), (-19.0, -37.6), (-19.0, -40.2)],
                        "bank_in", tol=0.55, timeout_each=40)
        self.village_buy_attempt("bank")
        self.goto_route([(-19.0, -37.6), (-19.0, -34.8)], "bank_out",
                        tol=0.6, timeout_each=35)
        # Baumarkt: door at x=-5.5 (north wall y=-36.5), buy point inside.
        self.goto_route([(-5.5, -34.8), (-5.5, -37.8), (-5.5, -39.4),
                         (-2.4, -41.2)], "baumarkt_in", tol=0.55,
                        timeout_each=40)
        self.village_buy_attempt("baumarkt")
        self.goto_route([(-5.5, -38.5), (-5.5, -34.8)], "baumarkt_out",
                        tol=0.6, timeout_each=35)
        # Markt: door at x=8 (north wall y=-36.5), buy point inside.
        self.goto_route([(8.0, -34.8), (8.0, -37.8), (10.6, -40.9)],
                        "markt_in", tol=0.55, timeout_each=40)
        self.village_buy_attempt("markt")

    # ---------------- scenario f tail: wait for a complaint ----------------
    def scenario_complaint_tail(self):
        gen = self.count("complaint resident=")
        if gen > 0:
            self.say("COMPLAINT_TAIL already gen=%d handled=%d"
                     % (gen, self.complaint_seen))
            return
        self.say("COMPLAINT_TAIL none yet, waiting/walking up to 45 s")
        deadline = time.time() + 45
        while time.time() < deadline and time.time() - self.t0 < self.max_seconds:
            self.service_tax()
            if self.count("complaint resident=") > 0:
                self.service_complaints()
                return
            self.hold("w", 0.8)
            time.sleep(0.3)
        if self.count("complaint resident=") == 0:
            self.record("f_complaint_triggered", None,
                        "no complaint generated during this run "
                        "(first complaint needs game time and an "
                        "uncared resident); banner checks apply only "
                        "if one appears")

    # ---------------- run / report ----------------
    def run_phases(self):
        if not self.scenario_boot():
            for name in ("b_forward_W", "b_back_S", "b_strafe_right_D",
                         "b_strafe_left_A", "c_station_done_1of6",
                         "d_caregiver_hire_L2", "g_door_exit_heim_halle",
                         "g_bulli_enter", "g_radio_title_change",
                         "g_driving_gas_kmh", "e_village_road_y_lt_minus25"):
                self.record(name, False, "skipped: boot failed")
            return
        for phase_name, fn in (
                ("movement", self.scenario_movement),
                ("station", self.scenario_station),
                ("hire_upgrade", self.scenario_hire_upgrade),
                ("driving_radio", self.scenario_driving_radio),
                ("village", self.scenario_village),
                ("complaint_tail", self.scenario_complaint_tail)):
            if self.proc.poll() is not None:
                self.bug("pcsx2 ended before phase %s rc=%s"
                         % (phase_name, self.proc.poll()))
                break
            if time.time() - self.t0 > self.max_seconds:
                self.bug("time budget exhausted before phase %s" % phase_name)
                break
            try:
                fn()
            except Exception as exc:
                self.bug("phase %s raised %r" % (phase_name, exc))
                self.record("phase_%s_completed" % phase_name, False,
                            repr(exc))
            self.service_complaints()
        # Overall / perf observations (warnings, not core gates).
        text = self.log_text()
        fs = self.frame_stats(text)
        exc = EXC_RE.search(text)
        self.record("overall_no_exception", exc is None,
                    exc.group(0) if exc else "")
        drops_note = "stats=%s" % fs
        if fs and (fs["max_dropped"] > 0 or fs["sum_pkdrop"] > 0):
            self.bug("frame packet drops during run: %s" % drops_note)
            self.record("overall_drops_observed", False, drops_note)
        else:
            self.record("overall_drops_observed", True, drops_note)
        if any(c["name"].startswith("f_complaint")
               and c["status"] == "PASS" for c in self.checks):
            pass  # complaint already verified inline when it appeared
        elif self.count("complaint resident=") > 0:
            self.record("f_complaint_walk", False,
                        "complaint appeared but no inline PASS recorded")
        for marker in ("tageskreis channel cancelled", "wallCols voll",
                       "WARN wallCols"):
            if marker in text:
                self.bug("log marker seen: %s" % marker)

    def verdict(self):
        required_fail = [c for c in self.checks
                         if c["status"] == "FAIL"
                         and c["name"] != "overall_drops_observed"]
        return len(required_fail) == 0 and self.boot_ok

    def write_report(self, iso_sha, elapsed):
        passed = self.verdict()
        lines = []
        lines.append("PLAYTEST_" + ("PASS" if passed else "FAIL"))
        lines.append("iso=%s" % self.iso)
        lines.append("iso_sha256=%s" % iso_sha)
        lines.append("elapsed_s=%.1f" % elapsed)
        lines.append("checks:")
        for c in self.checks:
            lines.append("  %s %s %s" % (c["status"], c["name"], c["detail"]))
        lines.append("bugs:")
        if self.bugs:
            for b in self.bugs:
                lines.append("  - %s" % b)
        else:
            lines.append("  - (none)")
        report = "\n".join(lines) + "\n"
        with open(os.path.join(self.outdir, "qa_report.txt"), "w") as fh:
            fh.write(report)
        data = {"verdict": "PASS" if passed else "FAIL",
                "iso": self.iso, "iso_sha256": iso_sha,
                "elapsed_s": round(elapsed, 1),
                "checks": self.checks, "bugs": self.bugs}
        with open(os.path.join(self.outdir, "qa_report.json"), "w") as fh:
            json.dump(data, fh, indent=2)
        self.say(report)
        return passed


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    script_dir = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument("iso", nargs="?", default=None,
                    help="ISO path (default ../poc_ps2.iso)")
    ap.add_argument("max_seconds", nargs="?", type=int, default=720)
    ap.add_argument("--outdir", default="/var/tmp/qa-playtest")
    ap.add_argument("--home", default="/tmp/playtest-home")
    ap.add_argument("--display", type=int, default=89)
    args = ap.parse_args()

    iso = args.iso or os.path.normpath(
        os.path.join(script_dir, "..", "poc_ps2.iso"))
    os.makedirs(args.outdir, exist_ok=True)
    qa = QA(iso, args.home, args.outdir, args.display, args.max_seconds)
    iso_sha = ""
    try:
        iso_sha = sha256_of(iso) if os.path.exists(iso) else "missing"
    except Exception:
        iso_sha = "unreadable"
    qa.say("QA iso=%s sha256=%s home=%s outdir=%s display=:%d"
           % (iso, iso_sha, args.home, args.outdir, args.display))
    if not os.path.exists(BIN):
        qa.record("pcsx2_binary", False, "missing %s" % BIN)
        qa.write_report(iso_sha, 0.0)
        return 1
    if not os.path.exists(iso):
        qa.record("iso_present", False, "missing %s" % iso)
        qa.write_report(iso_sha, 0.0)
        return 1
    try:
        qa.start()
        qa.run_phases()
    finally:
        qa.cleanup()
    # Keep the guest log next to the screenshots; truncate the copy
    # inside the tmp profile so it cannot grow without bound.
    if os.path.exists(qa.log_path):
        try:
            shutil.copyfile(qa.log_path,
                            os.path.join(args.outdir, "emulog.txt"))
            with open(qa.log_path, "wb"):
                pass
        except Exception as exc:
            qa.say("LOG_COPY failed %r" % exc)
    elapsed = time.time() - qa.t0
    passed = qa.write_report(iso_sha, elapsed)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())



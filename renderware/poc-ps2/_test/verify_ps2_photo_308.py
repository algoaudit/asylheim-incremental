#!/usr/bin/env python3
"""Regressionstest 308-photo: ppOnExit darf ohne aktive Fotomodus-
Sitzung die Host-Uhr (dayClock/weatherState) nicht ueberschreiben.

Hintergrund (Basis release12, renderware/poc-ps2): thirdPerson
startet als true, der Fotomodus (ahpPhotoOn / pp aktiv) ist aus.
Der erste R3-/L3-Toggle kippt thirdPerson nach false und rief im
alten Header bedingungslos ppOnExit auf, das die nie gespeicherten
Nullwerte (0.0f/0) in dayClock/weatherState schrieb.

Deckt ab:
  * Quell-Scan: Inaktiv-Guard in ppOnExit steht vor dem ersten
    Output-Write; ppOnEnter sichert das Paar weiterhin verbatim.
  * Laufzeit-Harness (g++ -std=c++98 -Wall -Wextra -Werror
    -pedantic): spiegelt den R3-Zweig aus main_ps2.cpp und prueft
    (1) Erst-Toggle aus initialem thirdPerson=true laesst
    10.50/Regen unveraendert, (2) echte Wiederherstellung nach
    GOLDSTUNDE-Vorschau exakt auf das gespeicherte Paar,
    (3) fuenf Ein-/Aus-Zyklen mit Vorschau-Ueberschreiben plus
    verirrte Exits ohne Sitzung, (4) Doppel-Exit laesst die
    weiterlaufende Uhr in Ruhe, (5) Null-Outputs ohne Crash.

Aufruf: python verify_ps2_photo_308.py  (Exit 0 = alles OK,
braucht g++ wie die Nachbar-Verifier; die Harness liegt als
String unten und wird in ein Temp-Verzeichnis geschrieben,
das danach automatisch entfernt wird.)
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
HEADER = os.path.normpath(os.path.join(HERE, "..", "gta_ps2_photo_polish.h"))
INC = os.path.dirname(HEADER)

RESULTS = []


def check(name, ok, detail=""):
    RESULTS.append(bool(ok))
    line = "%s %s" % ("PASS" if ok else "FAIL", name)
    if detail:
        line += " -- " + detail
    print(line)


def find_compiler():
    gxx = shutil.which("g++")
    if gxx:
        return gxx
    for cand in (r"C:\msys64\mingw64\bin\g++.exe",
                 r"C:\msys64\ucrt64\bin\g++.exe",
                 r"C:\msys64\usr\bin\g++.exe"):
        if os.path.isfile(cand):
            return cand
    return None


def header_checks(text):
    idx = text.find("ppOnExit(float *outHour, int *outWeather) {")
    check("308 ppOnExit gefunden", idx >= 0)
    if idx < 0:
        return
    seg = text[idx:idx + 800]
    guard = seg.find("if (!g_ppState.active) return;")
    write = seg.find("*outHour =")
    check("308 Inaktiv-Guard vor erstem Write",
          0 <= guard < write,
          "guard=%d write=%d" % (guard, write))
    check("308 ppOnEnter sichert verbatim",
          "g_ppState.realHour = realHour;" in text and
          "g_ppState.realWeather = realWeather;" in text)


HARNESS_SRC = r'''
// Harness fuer 308-photo: spiegelt den R3-Zweig aus main_ps2.cpp
// (thirdPerson-Kippe + ppOnEnter/ppOnExit) und prueft (1) den
// Erst-Toggle aus initialem thirdPerson=true ohne je aktivierten
// Fotomodus, (2) echte Wiederherstellung nach Lichtvorschau,
// (3) mehrfache Ein-/Aus-Zyklen, (4) Doppel-Exit, (5) Null-Outputs.
#include <stdio.h>
#include "gta_ps2_photo_polish.h"

static float dayClock;
static int weatherState;
static float prevDayClock;
static bool ahpPhotoOn;
static bool thirdPerson;
static int failures;

static void r3Toggle(void) {
    thirdPerson = !thirdPerson;
    if (thirdPerson) {
        ppOnEnter(dayClock, weatherState);
        ahpPhotoOn = true;
    } else {
        ppOnExit(&dayClock, &weatherState);
        prevDayClock = dayClock;
        ahpPhotoOn = false;
    }
}

static void check(const char *name, bool ok) {
    printf("%s %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok) failures++;
}

int main(void) {
    float h;
    int w;
    int i;
    int steps;
    static const float rh[5] = {8.0f, 13.0f, 19.75f, 0.5f, 10.5f};
    static const int rw[5] = {1, 2, 1, 2, 0};

    failures = 0;

    // Fall 1: Kalter Start. thirdPerson=true, Fotomodus nie an,
    // ppInit nie gerufen. Erster R3-Toggle kippt nach false.
    dayClock = 10.5f;
    weatherState = 2;
    prevDayClock = 10.5f;
    ahpPhotoOn = false;
    thirdPerson = true;
    r3Toggle();
    printf("CASE1 first-toggle dayClock=%.2f weather=%d expect 10.50/2\n",
           (double)dayClock, weatherState);
    check("CASE1", dayClock == 10.5f && weatherState == 2);

    // Fall 2: Echte Wiederherstellung nach Vorschau (GOLDSTUNDE).
    ppInit();
    dayClock = 10.5f;
    weatherState = 2;
    thirdPerson = false;
    ahpPhotoOn = false;
    r3Toggle(); // ein: sichert 10.50/2
    h = dayClock;
    w = weatherState;
    ppStepInput(false, false, true, &h, &w); // R1: LIVE -> GOLDSTUNDE
    dayClock = h;
    weatherState = w;
    printf("CASE2 preview dayClock=%.2f weather=%d expect 19.25/0\n",
           (double)dayClock, weatherState);
    check("CASE2-preview", dayClock == 19.25f && weatherState == 0);
    r3Toggle(); // aus: muss exakt 10.50/2 zurueckgeben
    printf("CASE2 restore dayClock=%.2f weather=%d expect 10.50/2\n",
           (double)dayClock, weatherState);
    check("CASE2", dayClock == 10.5f && weatherState == 2 &&
          prevDayClock == 10.5f && !ahpPhotoOn && !ppIsActive());

    // Fall 3: Fuinf echte Zyklen mit Vorschau-Ueberschreiben,
    // dazwischen verirrte Exits ohne aktive Sitzung.
    int c3fail = 0;
    ppInit();
    for (i = 0; i < 5; i++) {
        dayClock = rh[i];
        weatherState = rw[i];
        thirdPerson = false;
        ahpPhotoOn = false;
        ppOnExit(&dayClock, &weatherState); // ohne Enter: No-op
        if (!(dayClock == rh[i] && weatherState == rw[i])) {
            printf("CASE3 stray-exit i=%d dayClock=%.2f weather=%d\n",
                   i, (double)dayClock, weatherState);
            check("CASE3-stray", false);
            c3fail++;
        }
        r3Toggle(); // ein
        for (steps = 0; steps < (i % 4) + 1; steps++) {
            h = dayClock;
            w = weatherState;
            ppStepInput(false, false, true, &h, &w);
            dayClock = h;
            weatherState = w;
        }
        r3Toggle(); // aus
        if (!(dayClock == rh[i] && weatherState == rw[i])) {
            printf("CASE3 cycle i=%d dayClock=%.2f weather=%d expect %.2f/%d\n",
                   i, (double)dayClock, weatherState,
                   (double)rh[i], rw[i]);
            check("CASE3-cycle", false);
            c3fail++;
        }
    }
    check("CASE3", c3fail == 0);

    // Fall 4: Doppel-Exit. Nach echtem Exit darf ein zweiter
    // Exit die inzwischen weiterlaufende Uhr nicht anrühren.
    ppInit();
    ppOnEnter(15.25f, 1);
    dayClock = 23.25f;
    weatherState = 0;
    ppOnExit(&dayClock, &weatherState);
    check("CASE4-first", dayClock == 15.25f && weatherState == 1);
    dayClock = 16.0f;
    weatherState = 2;
    ppOnExit(&dayClock, &weatherState);
    printf("CASE4 second-exit dayClock=%.2f weather=%d expect 16.00/2\n",
           (double)dayClock, weatherState);
    check("CASE4", dayClock == 16.0f && weatherState == 2);

    // Fall 5: Null-Outputs sind erlaubt und setzen den Zustand zurueck.
    ppInit();
    ppOnExit(0, 0);
    ppOnEnter(9.5f, 1);
    ppOnExit(0, 0);
    check("CASE5", !ppIsActive() &&
          ppFrameMode() == PP_FRAME_REIN &&
          ppLightPreset() == PP_LIGHT_LIVE);

    printf("%s failures=%d\n", failures == 0 ? "HARNESS PASS" : "HARNESS FAIL",
           failures);
    return failures == 0 ? 0 : 1;
}
'''


def main():
    print("308-photo: %s" % HEADER)
    if not os.path.isfile(HEADER):
        check("308 Header vorhanden", False, HEADER)
        print("RESULT %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
        return 1
    with open(HEADER, "r", encoding="utf-8", errors="replace") as f:
        header_checks(f.read())

    gxx = find_compiler()
    check("308 g++ gefunden", gxx is not None, str(gxx))
    if gxx is None:
        print("RESULT %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
        return 1

    env = dict(os.environ)
    cdir = os.path.dirname(os.path.abspath(gxx))
    env["PATH"] = cdir + os.pathsep + env.get("PATH", "")

    with tempfile.TemporaryDirectory(prefix="asylheim-308-") as td:
        src = os.path.join(td, "harness.cpp")
        exe = os.path.join(td, "harness.exe")
        with open(src, "w", encoding="utf-8", newline="\n") as f:
            f.write(HARNESS_SRC)
        cmd = [gxx, "-std=c++98", "-Wall", "-Wextra", "-Werror",
               "-pedantic", "-O2", "-I", INC, src, "-o", exe]
        proc = subprocess.run(cmd, capture_output=True, text=True, env=env)
        check("308 Harness kompiliert (C++98, -Werror)",
              proc.returncode == 0,
              (proc.stderr or proc.stdout).strip()[:400])
        if proc.returncode != 0:
            print("RESULT %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
            return 1
        run = subprocess.run([exe], capture_output=True, text=True, env=env)
        out = run.stdout or ""
        for line in out.splitlines():
            print("  harness: " + line)
        check("308 Harness CASE1 Erst-Toggle behaelt Uhr",
              "CASE1 PASS" in out)
        check("308 Harness CASE2 echte Wiederherstellung",
              "CASE2 PASS" in out and "CASE2-preview PASS" in out)
        check("308 Harness CASE3 fuenf Zyklen exakt",
              "CASE3 PASS" in out)
        check("308 Harness CASE4 Doppel-Exit No-op",
              "CASE4 PASS" in out and "CASE4-first PASS" in out)
        check("308 Harness CASE5 Null-Outputs",
              "CASE5 PASS" in out)
        check("308 Harness gesamt PASS (Exit 0)",
              run.returncode == 0 and "HARNESS PASS" in out,
              "exit=%d" % run.returncode)

    ok = all(RESULTS) and len(RESULTS) > 0
    print("RESULT %d/%d PASS" % (sum(RESULTS), len(RESULTS)))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

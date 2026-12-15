#!/usr/bin/env python3
"""PS2 aktive Linie: HUD-/Fortschritts-/Fotomodus-Paket (wt-146) verdrahten.

Traegt die vier Module gta_trophies_toast.h, gta_hesepe_discovery.h,
gta_radio_eq_banner.h und gta_ps2_photo_polish.h in main_ps2.cpp der
aktiven Linie (Basis 3dc39e2) ein: Includes + Adapter-Stand, Checkpoint-
Felder (8-Orte-Maske, 10-Bit-Trophaeen-Maske), Save/Load, je-Bild-Ticks
(Entdeckung/Glocke, Trophaeen, Radio-EQ), R1-Senderwechsel im Bulli,
R3-Fotomodus mit VIERECK/L1/R1-Vorschau (echte Zeit/Wetter werden beim
Verlassen exakt wiederhergestellt) und HUD-Zeichnung (Gold-Toast,
Entdeckungs-Banner, Radio-EQ-Banner, Postkarten-/Sucher-Rahmen).
0 extra 3D-Boxen, 0 wallCols: nur 2D-HUD ueber emitScreenQuad(A)/drawUiText.

Jeder Schritt ist markerbasiert (// GTA-ACTIVE-HUD-PHOTO HOOK) und
vollstaendig idempotent: ein zweiter --apply-Lauf aendert nichts.
Anker sind exakte Zeilen der Basis 3dc39e2; fehlt ein Anker, bricht das
Skript mit Fehler ab statt halb zu schreiben.

Aufruf:
  python apply_ps2_active_hud_photo.py [--dry-run | --apply]
                                       [--target <pfad/zur/main_ps2.cpp>]
Ohne Flag gilt --dry-run (nur anzeigen, nichts schreiben).
"""
import argparse
import sys
from pathlib import Path

MARKER = "// GTA-ACTIVE-HUD-PHOTO HOOK"

# (Sentinel, Anker, Ersatz) - Ersatz enthaelt den Anker immer selbst.
# Mit "\n" (LF) geschrieben; die Datei-Zeilenenden werden beim Anwenden
# auf das erkannte Format (CRLF auf 3dc39e2) normalisiert.
STEPS = [
    ("#include \"gta_trophies_toast.h\"",
     '#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)\n',
     '#include "gta_ps2_gfx_hero_polish.h" // PORT-DRESSING // Anti-Aliased-Schrift 256x128, proportional (tools/gen_ps2_font.py)\n'
     '#include "gta_trophies_toast.h" // GTA-ACTIVE-HUD-PHOTO HOOK: 10 Trophaeen + Gold-Toast oben mittig (C++98)\n'
     '#include "gta_hesepe_discovery.h" // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Entdeckung + Kirchturm-Glocke (C++98)\n'
     '#include "gta_radio_eq_banner.h" // GTA-ACTIVE-HUD-PHOTO HOOK: Bulli-Radio-EQ-Banner 280 px (C++98)\n'
     '#include "gta_ps2_photo_polish.h" // GTA-ACTIVE-HUD-PHOTO HOOK: Postkarten-/Sucher-Rahmen + Live-Lichtvorschau\n'
     'static GtaHesepeDiscovery ahpHdState; // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungs-Stand (Maske im Checkpoint)\n'
     'static int ahpRadioMode = 0; // GTA-ACTIVE-HUD-PHOTO HOOK: Bulli-Sender 0..3 (R1 im Bulli)\n'
     'static bool ahpPhotoOn = false; // GTA-ACTIVE-HUD-PHOTO HOOK: Fotomodus ueber R3 (Kamera-Schalter)\n'
     'static int ahpLastDeliveries = 0; // GTA-ACTIVE-HUD-PHOTO HOOK: Adapter fuer AUFTRAGS-SERIE X3\n'
     'static int ahpDeliveryStreak = 0; // GTA-ACTIVE-HUD-PHOTO HOOK: Lieferungen in Folge (Adapter)\n'
     'static void ahpTrFrameHook(float dt); // GTA-ACTIVE-HUD-PHOTO HOOK fwd (Definition vor updateGame)\n'),
    ("unsigned int hdMask;",
     "    bool invTaken[8];\n};\n",
     "    bool invTaken[8];\n"
     "    unsigned int hdMask; // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Maske (hdGetMask/hdSetMask)\n"
     "    unsigned int trTrophyMask; // GTA-ACTIVE-HUD-PHOTO HOOK: 10-Bit-Trophaeen-Maske (trGetMask/trSetMask)\n"
     "};\n"),
    ("checkpoint.hdMask = hdGetMask(&ahpHdState);",
     "    checkpoint.invCoffeeT = invCoffeeT;\n",
     "    checkpoint.invCoffeeT = invCoffeeT;\n"
     "    checkpoint.hdMask = hdGetMask(&ahpHdState); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungen sichern\n"
     "    checkpoint.trTrophyMask = trGetMask(); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen sichern\n"),
    ("hdSetMask(&ahpHdState, checkpoint.hdMask);",
     "    synResetEvent();        // synagogue event restarts calmly; items stay\n",
     "    hdInit(&ahpHdState); // GTA-ACTIVE-HUD-PHOTO HOOK: Neustart/Init (Banner/Uhr ruhig)\n"
     "    hdSetMask(&ahpHdState, checkpoint.hdMask); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungen laden\n"
     "    trSetMask(checkpoint.trTrophyMask); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen laden (Queue bleibt Sitzung)\n"
     "    ahpRadioMode = 0; rebReset(); // GTA-ACTIVE-HUD-PHOTO HOOK: Radio-Banner ruhig nach Laden\n"
     "    ahpLastDeliveries = incrDeliveries; ahpDeliveryStreak = 0; // GTA-ACTIVE-HUD-PHOTO HOOK\n"
     "    synResetEvent();        // synagogue event restarts calmly; items stay\n"),
]

TR_DEF = (
    'static int ahpZoneAt(float px, float py) { // GTA-ACTIVE-HUD-PHOTO HOOK: 6 Aussenzonen um die Halle (Adapter)\n'
    '    float dx = px, dy = py + 4.8f; // Spawn (0,-4.8) ist der Mittelpunkt\n'
    '    float ax = dx < 0.0f ? -dx : dx, ay = dy < 0.0f ? -dy : dy;\n'
    '    if (dx * dx + dy * dy < 14400.0f) return -1; // 120 m: Halle selbst zaehlt nicht als Aussenzone\n'
    '    if (ax > ay * 1.5f) return dx > 0.0f ? 0 : 3; // Ost / West\n'
    '    if (ay > ax * 1.5f) return dy > 0.0f ? 1 : 4; // Nord / Sued\n'
    '    return (dx > 0.0f && dy > 0.0f) ? 2 : 5; // Nordost / uebrige Diagonale\n'
    '}\n'
    'static void ahpTrFrameHook(float dt) { // GTA-ACTIVE-HUD-PHOTO HOOK: 10 Live-Trigger + Toast-Uhr\n'
    '    int sfxOut;\n'
    '    float px, py;\n'
    '    if (msgModal || ahpPhotoOn) return; // GTA-ACTIVE-HUD-PHOTO HOOK: Modal/Foto haelt den Stand an\n'
    '    px = drivingBulli ? bulliX : playerX;\n'
    '    py = drivingBulli ? bulliY : playerY;\n'
    '    sfxOut = 0;\n'
    '    if (dayNumber >= 1) trUnlock(TR_ERSTER_TAG, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK: Erfolgs-Fanfare wie beim Upgrade\n'
    '    sfxOut = 0;\n'
    '    if (drivingBulli && bulliSpeed * 3.6f >= 80.0f) trUnlock(TR_B68_SCHNELLFAHRER, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    if (!checkpointInside && !playerInHall()) { // GTA-ACTIVE-HUD-PHOTO HOOK: Aussenzonen draussen zaehlen\n'
    '        if (trRecordZone(ahpZoneAt(px, py)) == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    }\n'
    '    sfxOut = 0;\n'
    '    if (ruf >= 90) trUnlock(TR_MUSTERHEIM_RUF90, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    sfxOut = 0;\n'
    '    if (privHausStufe >= 1) trUnlock(TR_EIGENHEIM, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    sfxOut = 0;\n'
    '    if (upBettenLv >= 1 && upTempoLv >= 1 && upBotLv >= 1 && upQualLv >= 1) // GTA-ACTIVE-HUD-PHOTO HOOK: alle 4 Ausbauten aktiv\n'
    '        trUnlock(TR_VOLL_AUSBAU, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    sfxOut = 0;\n'
    '    if (missionCount >= 1) trUnlock(TR_BAHNHOF_KURIER, &sfxOut); // GTA-ACTIVE-HUD-PHOTO HOOK: erster Auftrag erledigt\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    if (incrDeliveries > ahpLastDeliveries) { // GTA-ACTIVE-HUD-PHOTO HOOK: Liefer-Serie mitzaehlen\n'
    '        ahpDeliveryStreak += incrDeliveries - ahpLastDeliveries;\n'
    '        ahpLastDeliveries = incrDeliveries;\n'
    '    }\n'
    '    sfxOut = 0;\n'
    '    if (ahpDeliveryStreak >= 3) trUnlock(TR_AUFTRAGS_SERIE_X3, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    sfxOut = 0;\n'
    '    if (drivingBulli && (dayClock >= 20.0f || dayClock < 6.0f)) trUnlock(TR_NACHTSCHICHT, &sfxOut); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    sfxOut = 0;\n'
    '    if (geld >= 2500) trUnlock(TR_KASSENKROESUS, &sfxOut);\n'
    '    if (sfxOut == 1) sfxPlay(7); // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '    trTick(dt); // GTA-ACTIVE-HUD-PHOTO HOOK: Toast-Uhr 3,6 s (Slide/Hold/Slide-out)\n'
    '}\n'
    '\n'
)

STEPS += [
    ("static void ahpTrFrameHook(float dt) {",
     "static void updateGame(float dt, float elapsed) {\n",
     TR_DEF + "static void updateGame(float dt, float elapsed) {\n"),
    ("hdTick(&ahpHdState, dt, drivingBulli ? bulliX : playerX,",
     "    if (gainTtl > 0.0f) gainTtl -= dt;\n",
     "    if (gainTtl > 0.0f) gainTtl -= dt;\n"
     "    {   // GTA-ACTIVE-HUD-PHOTO HOOK: 8-Orte-Entdeckung + Kirchturm-Glocke je Live-Bild\n"
     "        int ahpBonus = 0;\n"
     "        int ahpSfx = 0;\n"
     "        hdTick(&ahpHdState, dt, drivingBulli ? bulliX : playerX,\n"
     "               drivingBulli ? bulliY : playerY,\n"
     "               (checkpointInside || playerInHall()) ? 1 : 0,\n"
     "               dayClock, &ahpBonus, &ahpSfx);\n"
     "        if (ahpBonus > 0) { // GTA-ACTIVE-HUD-PHOTO HOOK: +25 EUR je Ort, +100 EUR komplett (=300)\n"
     "            geld += ahpBonus;\n"
     "            totalEarned += ahpBonus; incrEarned += ahpBonus;\n"
     "            gainShown = ahpBonus; gainTtl = 1.6f;\n"
     "            audioTone(1);\n"
     "            sfxPlay(7);\n"
     "        }\n"
     "        if (ahpSfx == HD_SFX_BELL) { // GTA-ACTIVE-HUD-PHOTO HOOK: Glockenschlag zur vollen Stunde im Ortskern\n"
     "            audioTone(1);\n"
     "            printf(\"hesepe church bell hour=%.1f\\n\", (double)dayClock);\n"
     "            fflush(stdout);\n"
     "        }\n"
     "    }\n"
     "    ahpTrFrameHook(dt); // GTA-ACTIVE-HUD-PHOTO HOOK: Trophaeen je Spielbild (Hauptmenue/Pause oben schon raus)\n"),
    ("rebTick(dt, drivingBulli);",
     "    if (drivingBulli) updateBulliDriving(dt, buttons, pressed, elapsed);\n",
     "    if (drivingBulli) updateBulliDriving(dt, buttons, pressed, elapsed);\n"
     "    rebTick(dt, drivingBulli); // GTA-ACTIVE-HUD-PHOTO HOOK: !drivingBulli beendet das Banner sofort\n"),
    ("rebTrigger(ahpRadioMode); // GTA-ACTIVE-HUD-PHOTO HOOK: EQ-Banner zum Senderwechsel",
     "    if (bulliHornCd > 0.0f) bulliHornCd -= dt;\n",
     "    if (bulliHornCd > 0.0f) bulliHornCd -= dt;\n"
     "    if (pressed & (uint32)sk::PADR1) { // GTA-ACTIVE-HUD-PHOTO HOOK: R1 = naechster Bulli-Sender\n"
     "        ahpRadioMode = (ahpRadioMode + 1) % 4;\n"
     "        rebTrigger(ahpRadioMode); // GTA-ACTIVE-HUD-PHOTO HOOK: EQ-Banner zum Senderwechsel\n"
     "        showMsg(\"BULLI-RADIO\", rebStationName(ahpRadioMode), \"R1 = NAECHSTER SENDER\",\n"
     "                \"\", 255, 190, 90, 2.5f, false);\n"
     "        audioTone(0);\n"
     "        printf(\"bulli radio mode=%d name=%s\\n\", ahpRadioMode, rebStationName(ahpRadioMode));\n"
     "        fflush(stdout);\n"
     "    }\n"),
    ("if (ahpRadioMode > 0) rebTrigger(ahpRadioMode);",
     "            drivingBulli = true;\n            sfxPlay(12);\n            bulliSpeed = 0.0f;\n",
     "            drivingBulli = true;\n"
     "            sfxPlay(12);\n"
     "            if (ahpRadioMode > 0) rebTrigger(ahpRadioMode); // GTA-ACTIVE-HUD-PHOTO HOOK: Banner beim Einsteigen mit aktivem Radio\n"
     "            bulliSpeed = 0.0f;\n"),
]

PHOTO_ENTER = (
    "            thirdPerson = !thirdPerson;\n"
    "            if (thirdPerson) { // GTA-ACTIVE-HUD-PHOTO HOOK: R3 an = Fotomodus (echte Stunde/Wetter sichern)\n"
    "                ppOnEnter(dayClock, weatherState);\n"
    "                ahpPhotoOn = true;\n"
    "            } else { // GTA-ACTIVE-HUD-PHOTO HOOK: R3 aus = exakt gesichertes Paar zurueck (kein Cheat)\n"
    "                ppOnExit(&dayClock, &weatherState);\n"
    "                prevDayClock = dayClock;\n"
    "                ahpPhotoOn = false;\n"
    "            }\n"
    "            printf(\"camera thirdperson=%d yaw=%.2f\\n\",\n"
)

PHOTO_STEP = (
    "    if (ahpPhotoOn && drivingBulli) { // GTA-ACTIVE-HUD-PHOTO HOOK: Fahren beendet den Fotomodus sauber\n"
    "        ppOnExit(&dayClock, &weatherState);\n"
    "        prevDayClock = dayClock;\n"
    "        ahpPhotoOn = false;\n"
    "    }\n"
    "    if (ahpPhotoOn) { // GTA-ACTIVE-HUD-PHOTO HOOK: VIERECK=Rahmen, L1/R1=Lichtvorschau je Bild\n"
    "        float ahpHour = dayClock;\n"
    "        int ahpWeather = weatherState;\n"
    "        int ahpPrevFrame = ppFrameMode();\n"
    "        int ahpPrevLight = ppLightPreset();\n"
    "        bool ahpSq = (pressed & (uint32)sk::PADSQUARE) != 0 && !drivingBulli;\n"
    "        bool ahpL1 = (pressed & (uint32)sk::PADL1) != 0 && !drivingBulli;\n"
    "        bool ahpR1 = (pressed & (uint32)sk::PADR1) != 0 && !drivingBulli;\n"
    "        ppStepInput(ahpSq, ahpL1, ahpR1, &ahpHour, &ahpWeather);\n"
    "        dayClock = ahpHour; // GTA-ACTIVE-HUD-PHOTO HOOK: Vorschau wirkt nur im Fotomodus\n"
    "        weatherState = ahpWeather;\n"
    "        prevDayClock = dayClock;\n"
    "        if (ahpSq || ahpL1 || ahpR1) // GTA-ACTIVE-HUD-PHOTO HOOK: diese Tasten gehoeren der Vorschau\n"
    "            pressed &= ~((uint32)sk::PADSQUARE | (uint32)sk::PADL1 | (uint32)sk::PADR1);\n"
    "        if (ppFrameMode() != ahpPrevFrame || ppLightPreset() != ahpPrevLight) {\n"
    "            printf(\"photo polish frame=%s light=%s\\n\", ppFrameName(), ppLightName());\n"
    "            fflush(stdout);\n"
    "            audioTone(0); // GTA-ACTIVE-HUD-PHOTO HOOK: Klick als Rueckmeldung (Vorschau bleibt HUD-frei)\n"
    "        }\n"
    "    }\n"
)

HUD_ADAPTERS = (
    'static void ahpQuadA(void *ctx, float x, float y, float w, float h, // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '                     int r, int g, int b, int a) {\n'
    '    emitScreenQuadA((qword_t **)ctx, x, y, w, h, r, g, b, a);\n'
    '}\n'
    'static float ahpText(void *ctx, float x, float y, const char *text, // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '                     int r, int g, int b, float scale) {\n'
    '    return drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale);\n'
    '}\n'
    'static void ahpQuadV(void *ctx, float x, float y, float w, float h, // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '                     int r, int g, int b) {\n'
    '    emitScreenQuad((qword_t **)ctx, x, y, w, h, r, g, b);\n'
    '}\n'
    'static void ahpTextV(void *ctx, float x, float y, const char *text, // GTA-ACTIVE-HUD-PHOTO HOOK\n'
    '                     int r, int g, int b, float scale) {\n'
    '    drawUiText((qword_t **)ctx, x, y, text, r, g, b, scale);\n'
    '}\n'
)

STEPS += [
    ("ppOnEnter(dayClock, weatherState);",
     "            thirdPerson = !thirdPerson;\n            printf(\"camera thirdperson=%d yaw=%.2f\\n\",\n",
     PHOTO_ENTER),
    ("ppStepInput(ahpSq, ahpL1, ahpR1, &ahpHour, &ahpWeather);",
     "    }\n    // Kaffee-Boost: 15 s Sprint ohne Ausdauer-Verbrauch.\n",
     "    }\n" + PHOTO_STEP + "    // Kaffee-Boost: 15 s Sprint ohne Ausdauer-Verbrauch.\n"),
    ("static void ahpQuadA(void *ctx, float x, float y, float w, float h,",
     "static void drawHud(qword_t **q) {\n",
     HUD_ADAPTERS + "static void drawHud(qword_t **q) {\n"),
    ("hdDrawBanner(&ahpHdState, ahpQuadA, ahpText, q);",
     "        emitUiStateOff(q);\n        return;\n    }\n",
     "        emitUiStateOff(q);\n        return;\n    }\n"
     "    if (gameState == GS_PLAY && !pauseOpen && !msgModal && !ahpPhotoOn) { // GTA-ACTIVE-HUD-PHOTO HOOK\n"
     "        hdDrawBanner(&ahpHdState, ahpQuadA, ahpText, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Entdeckungs-Banner nur im Spiel-HUD\n"
     "        trDrawToast(ahpQuadA, ahpText, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Gold-Toast oben mittig (nie Menue/Foto/Pause)\n"
     "    }\n"
     "    if (gameState == GS_PLAY && !pauseOpen && !ahpPhotoOn && !trIsShowing()) // GTA-ACTIVE-HUD-PHOTO HOOK\n"
     "        rebDraw(ahpQuadV, ahpTextV, q); // GTA-ACTIVE-HUD-PHOTO HOOK: Radio-EQ-Banner (Toast hat Vorrang, nichts ueberlappt)\n"),
    ("ppDraw(ahpQuadA, q, ahpText, q, 0, dayClock);",
     "    if (gameState == GS_PLAY && !pauseOpen) drawRadar(q); // Pause: Radar aus\n",
     "    if (gameState == GS_PLAY && !pauseOpen) drawRadar(q); // Pause: Radar aus\n"
     "    if (ahpPhotoOn && gameState == GS_PLAY && !pauseOpen && !msgModal) // GTA-ACTIVE-HUD-PHOTO HOOK\n"
     "        ppDraw(ahpQuadA, q, ahpText, q, 0, dayClock); // GTA-ACTIVE-HUD-PHOTO HOOK: Rahmen ueber dem HUD (REIN = 0 Quads wie bisher)\n"),
]


def apply_steps(text, nl):
    """Alle Schritte auf den (LF-normalisierten) Text anwenden."""
    out = text
    done = []
    for idx, (sentinel, anchor, repl) in enumerate(STEPS, 1):
        if sentinel in out:
            done.append("step %d: schon vorhanden (uebersprungen)" % idx)
            continue
        count = out.count(anchor)
        if count != 1:
            raise SystemExit("FEHLER Schritt %d: Anker %d-mal gefunden (erwartet 1): %r"
                             % (idx, count, anchor[:80]))
        out = out.replace(anchor, repl, 1)
        done.append("step %d: eingetraegt" % idx)
    return out, done


def main(argv=None):
    ap = argparse.ArgumentParser(description="wt-146 HUD/Foto-Paket in main_ps2.cpp verdrahten")
    ap.add_argument("--dry-run", action="store_true", help="nur anzeigen, nichts schreiben (Standard)")
    ap.add_argument("--apply", action="store_true", help="Aenderungen in die Zieldatei schreiben")
    ap.add_argument("--target", default=None, help="Pfad zu main_ps2.cpp (Standard: ../main_ps2.cpp)")
    args = ap.parse_args(argv)
    if args.dry_run and args.apply:
        ap.error("--dry-run und --apply schliessen sich aus")
    target = Path(args.target) if args.target else Path(__file__).resolve().parent.parent / "main_ps2.cpp"
    if not target.is_file():
        raise SystemExit("FEHLER Zieldatei fehlt: %s" % target)
    raw = target.read_bytes()
    nl = "\r\n" if b"\r\n" in raw else "\n"
    text = raw.decode("utf-8", errors="surrogateescape").replace("\r\n", "\n")
    new_text, done = apply_steps(text, nl)
    changed = new_text != text
    for line in done:
        print(line)
    print("marker %r: %d Treffer" % (MARKER, new_text.count(MARKER)))
    print("schritte=%d geaendert=%s zeilenenden=%r" % (len(STEPS), changed, nl))
    if args.apply:
        if changed:
            data = new_text.replace("\n", nl).encode("utf-8", errors="surrogateescape")
            target.write_bytes(data)
            print("ANGEWENDET: %s" % target)
        else:
            print("KEINE AENDERUNG (idempotent): %s" % target)
    else:
        print("DRY-RUN: nichts geschrieben%s" % (" (wuerde aendern)" if changed else " (schon auf Stand)"))
    return 0


if __name__ == "__main__":
    sys.exit(main())


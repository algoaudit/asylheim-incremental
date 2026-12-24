// 479: historische Beschreibung unten. Jetzt Hauptauftrag am Tor mit Checkpoint.
// "LEYLAS BANK-BRIEF" (PS2, C++98, reine Logik ohne Engine-Abhaengigkeit).
//
// Handlung: Leyla im Schlafzimmer-Nordwest wartet auf eine beglaubigte Kopie der
// Bank. Der Spieler nimmt den Auftrag im Dialog an (oder lehnt ab),
// geht zu Fuss in die Bankfiliale Hesepe (BERATER, bestehender Dorf-
// punkt), entscheidet dort sorgfaeltig oder schnell und bringt den
// Brief zu Leyla zurueck. Belohnt wird genau einmal am Ende.
//
// Etappen (spielbar, keine Texteinblendung allein):
//   IDLE -> (Heimzone) DIALOG_HEIM -> GO_BANK -> (Bankzone) DIALOG_BANK
//        -> RETURN -> (Heimzone) DONE. Ablehnen/Abbruch/Zeitablauf
//        fuehren zurueck nach IDLE (mit Abklingzeit), ohne Strafe an
//        der Hauptstory: missionDone/storyChapter werden nie beruehrt.
//
// Zeit/Pause: dorf394Tick(blocked=1) friert Timer, Zonen und Etappen
// vollstaendig ein (Pause, Modal, Menue, Fotomodus meldet der Adapter
// als blocked). Die 480 s laufen nur im offenen Spiel.
//
// Belohnung genau einmal: Der Adapter fuehrt das Fertig-Bit im
// bestehenden milestoneMask-Feld (Bit 10, s. Dorf394DoneBit). Der
// Zaehler milestoneCountForMask wertet nur Bits 0..9 aus, der
// Meilenstein-Faktor bleibt unveraendert. Das Checkpoint-Format
// (CheckpointState) aendert sich nicht; der fluechtige Etappenstand
// wird beim Laden verworfen (DONE bleibt ueber das Bit erhalten,
// eine laufende Mission beginnt nach dem Laden neu bei IDLE).
#ifndef GTA_DORF_MISSION394_H
#define GTA_DORF_MISSION394_H

#include <cstddef> // NULL (C++98)

// ---- Etappen ---------------------------------------------------------
enum Dorf394Stage {
    DM394_IDLE = 0,        // kein Auftrag; Heimzone oeffnet den Dialog
    DM394_DIALOG_HEIM = 1, // Leyla-Dialog offen (Modal, Adapter fuehrt)
    DM394_GO_BANK = 2,     // zur Bankfiliale gehen (Timer laeuft)
    DM394_DIALOG_BANK = 3, // Berater-Dialog offen (Modal, Adapter fuehrt)
    DM394_RETURN = 4,      // Brief zurueck zu Leyla bringen (Timer laeuft)
    DM394_DONE = 5         // bezahlt und fertig (nur ueber Done-Bit)
};
// ---- Ereignisse von Tick/Choose an den Adapter -----------------------
enum Dorf394Event {
    DM394_EV_NONE = 0,
    DM394_EV_OPEN_HEIM = 1,    // Leyla-Dialog zeigen (modal)
    DM394_EV_OPEN_BANK = 2,    // Berater-Dialog zeigen (modal)
    DM394_EV_PAY = 3,          // Rueckkehr fertig: einmal auszahlen
    DM394_EV_EXPIRED = 4,      // Zeit um: zurueck nach IDLE, kein Lohn
    DM394_EV_ACCEPTED = 5,     // Heim-Dialog: angenommen
    DM394_EV_DECLINED = 6,     // Heim-Dialog: abgelehnt (Ruf 0, 407-LEBEN)
    DM394_EV_PICKED_CAREFUL = 7, // Bank-Dialog: sorgfaeltig (60 EUR/+6)
    DM394_EV_PICKED_QUICK = 8,   // Bank-Dialog: schnell (35 EUR/+3)
    DM394_EV_ABORTED_BANK = 9    // Bank-Dialog: spaeter (bleibt GO_BANK)
};
// ---- Entscheidungen im Dialog ----------------------------------------
enum Dorf394Choice {
    DM394_CHOICE_NONE = 0,
    DM394_CHOICE_NO = 1,       // Kreis: ablehnen / spaeter waehlen
    DM394_CHOICE_CAREFUL = 2,  // Kreuz: annehmen / sorgfaeltig
    DM394_CHOICE_QUICK = 3     // Viereck: schnell (nur Bank-Dialog)
};

// ---- Orte (bestehende Punkte, keine neuen Gebaeude) -------------------
// Heim bei Leyla: ihre echte NPC-Position (makeNpc LEYLA (-9,4.6)
// in main_ps2.cpp). Spawn (0,-4.8) liegt 13,2 m entfernt - kein
// Sofort-Trigger. 407-LEBEN-Fix: die 394-Zone (-4,-6) lag 11,8 m
// neben der Figur und war so nicht ausloesbar wie beschrieben.
static const float kDorf394HeimX = -821.8993f; // LAB522 (LAB-b C01): lokal (-3.4,-11.2) -> LAB-Frame (Aushang an der SE-Fassade)
static const float kDorf394HeimY = 548.4336f; // LAB522 (LAB-b C01)
static const float kDorf394HeimR = 2.6f;
// Bankfiliale Hesepe, Person des BERATER (village_data.h bank):
// (-19,-42.9); Radius faengt den Schalterbereich im Laden ab.
static const float kDorf394BankX = -19.0f;
static const float kDorf394BankY = -8.6f; // 596: Bank an Regerstrasse // 479: Abholfenster
static const float kDorf394BankR = 3.5f;

// ---- Zeiten und Belohnungen (Basis, Meilenstein-Faktor extra) --------
static const float kDorf394ZeitLimit = 480.0f; // Sekunden ab Annahme
static const int kDorf394RufAblehnen = 0;      // 407-LEBEN: freiwilliges Ablehnen ohne Rufstrafe
static const int kDorf394GeldSorgfaeltig = 60;
static const int kDorf394RufSorgfaeltig = 6;
static const int kDorf394GeldSchnell = 35;
static const int kDorf394RufSchnell = 3;
static const float kDorf394AbklingZeit = 20.0f; // nach Ablehnen/Ablauf

// Fertig-Bit im bestehenden milestoneMask-Feld (kein Formatwechsel).
#define DM394_DONE_BIT (1u << 10)

// 479: Der Checkpoint speichert die Reise und setzt offene Dialoge zurueck.
struct Dorf394State {
    int stage;      // Dorf394Stage
    int choice;     // gewaehlte Art am Bank-Dialog (0/2/3)
    float timeLeft; // Restsekunden bis zum Ablauf (nur GO_BANK/RETURN)
    float cooldown; // Abklingzeit in IDLE nach Ablehnen/Ablauf
    int latch;      // 1 = Zone schon ausgeloest, erst Austritt loescht
    int paid;       // fluechtiges Spiegel-Flag (Done-Bit ist Wahrheit)
};

inline void dorf394Init(Dorf394State *st) {
    if (st == NULL) return;
    st->stage = DM394_IDLE;
    st->choice = DM394_CHOICE_NONE;
    st->timeLeft = 0.0f;
    st->cooldown = 0.0f;
    st->latch = 0;
    st->paid = 0;
}
// Stand auf gueltige Werte zwingen; korrupte Etappe faellt nach IDLE
// (nie in DONE, damit ein kaputter Stand keinen Lohn blockt/erzeugt).
inline void dorf394Sanitize(Dorf394State *st) {
    if (st == NULL) return;
    if (st->stage < DM394_IDLE || st->stage > DM394_DONE)
        st->stage = DM394_IDLE;
    if (st->choice != DM394_CHOICE_NONE && st->choice != DM394_CHOICE_CAREFUL
        && st->choice != DM394_CHOICE_QUICK)
        st->choice = DM394_CHOICE_NONE;
    if (st->timeLeft < 0.0f) st->timeLeft = 0.0f;
    if (st->cooldown < 0.0f) st->cooldown = 0.0f;
    if (st->latch != 0) st->latch = 1;
    if (st->paid != 0) st->paid = 1;
    if ((st->stage == DM394_GO_BANK || st->stage == DM394_RETURN)
        && st->timeLeft <= 0.0f)
        st->timeLeft = kDorf394ZeitLimit;
    // Dialog-Etappen bleiben stehen: der Adapter fuehrt sie per Choose.
}
// Stand nach einem Laden zuruecksetzen: nie mitten im Dialog, eine
// laufende Mission beginnt bei IDLE neu; DONE folgt dem Done-Bit.
inline void dorf394StateOnLoad(Dorf394State *st, int doneBit) {
    if (st == NULL) return;
    dorf394Init(st);
    if (doneBit) {
        st->stage = DM394_DONE;
        st->paid = 1;
    }
}

// ---- Zielpunkt der Etappe (fuer HUD-Abstand im Adapter) ---------------
inline int dorf394TargetFor(int stage, float *xOut, float *yOut) {
    if (xOut == NULL || yOut == NULL) return 0;
    if (stage == DM394_IDLE || stage == DM394_DIALOG_HEIM
        || stage == DM394_RETURN) {
        *xOut = kDorf394HeimX;
        *yOut = kDorf394HeimY;
        return 1;
    }
    if (stage == DM394_GO_BANK || stage == DM394_DIALOG_BANK) {
        *xOut = kDorf394BankX;
        *yOut = kDorf394BankY;
        return 1;
    }
    return 0; // DONE: kein Ziel
}
// Quadratische Distanz (ohne Wurzel, Host- und EE-freundlich).
inline float dorf394Dist2(float x, float y, float tx, float ty) {
    float dx = x - tx;
    float dy = y - ty;
    return dx * dx + dy * dy;
}
inline int dorf394InZone(float x, float y, float tx, float ty, float r) {
    return dorf394Dist2(x, y, tx, ty) <= r * r ? 1 : 0;
}

// ---- Belohnung der Bank-Entscheidung ----------------------------------
inline int dorf394RewardGeld(int choice) {
    if (choice == DM394_CHOICE_CAREFUL) return kDorf394GeldSorgfaeltig;
    if (choice == DM394_CHOICE_QUICK) return kDorf394GeldSchnell;
    return 0;
}
inline int dorf394RewardRuf(int choice) {
    if (choice == DM394_CHOICE_CAREFUL) return kDorf394RufSorgfaeltig;
    if (choice == DM394_CHOICE_QUICK) return kDorf394RufSchnell;
    return 0;
}

// ---- Dialog-Entscheidung (Adapter schliesst das Modal danach) ---------
// Ohne offenen Dialog wirkungslos (Rueckgabe DM394_EV_NONE).
inline int dorf394Choose(Dorf394State *st, int choice) {
    if (st == NULL) return DM394_EV_NONE;
    dorf394Sanitize(st);
    if (st->stage == DM394_DIALOG_HEIM) {
        if (choice == DM394_CHOICE_CAREFUL) { // Kreuz: annehmen
            st->stage = DM394_GO_BANK;
            st->choice = DM394_CHOICE_NONE;
            st->timeLeft = kDorf394ZeitLimit;
            st->cooldown = 0.0f;
            return DM394_EV_ACCEPTED;
        }
        if (choice == DM394_CHOICE_NO) { // Kreis: ablehnen
            st->stage = DM394_IDLE;
            st->choice = DM394_CHOICE_NONE;
            st->timeLeft = 0.0f;
            st->cooldown = kDorf394AbklingZeit;
            return DM394_EV_DECLINED;
        }
        return DM394_EV_NONE; // Viereck hilft hier nicht weiter
    }
    if (st->stage == DM394_DIALOG_BANK) {
        if (choice == DM394_CHOICE_CAREFUL || choice == DM394_CHOICE_QUICK) {
            st->stage = DM394_RETURN;
            st->choice = choice;
            st->latch = 0;
            return choice == DM394_CHOICE_CAREFUL
                       ? DM394_EV_PICKED_CAREFUL
                       : DM394_EV_PICKED_QUICK;
        }
        if (choice == DM394_CHOICE_NO) { // Kreis: Auswahl spaeter
            st->stage = DM394_GO_BANK;
            st->choice = DM394_CHOICE_NONE;
            // latch bleibt 1: neuer Dialog erst nach Austritt/Wiedereintritt
            return DM394_EV_ABORTED_BANK;
        }
        return DM394_EV_NONE;
    }
    return DM394_EV_NONE;
}

// ---- Zeit- und Zonen-Takt je Spielbild --------------------------------
// blocked != 0 (Pause/Modal/Menue/Foto): nichts bewegt sich, auch die
// Zonen-Ausloesung nicht. doneBit != 0 schliesst die Mission fuer
// immer (Etappe DONE, kein Ereignis - kein zweiter Lohn moeglich).
// Rueckkehr loest DM394_EV_PAY hoechstens einmal aus: der Schritt
// wechselt die Etappe sofort nach DONE, jeder weitere Takt ist leer.
inline int dorf394Tick(Dorf394State *st, float dt, float px, float py,
                       int blocked, int doneBit) {
    if (st == NULL) return DM394_EV_NONE;
    if (dt < 0.0f) dt = 0.0f;
    dorf394Sanitize(st);
    if (doneBit) {
        st->stage = DM394_DONE;
        st->paid = 1;
        st->timeLeft = 0.0f;
        return DM394_EV_NONE;
    }
    if (st->stage == DM394_DONE) return DM394_EV_NONE;
    if (blocked) return DM394_EV_NONE;
    if (st->stage == DM394_DIALOG_HEIM || st->stage == DM394_DIALOG_BANK)
        return DM394_EV_NONE; // Modal gehoert dem Adapter (Choose)

    if (st->stage == DM394_IDLE) {
        if (st->cooldown > 0.0f) {
            st->cooldown -= dt;
            if (st->cooldown < 0.0f) st->cooldown = 0.0f;
        }
        if (!dorf394InZone(px, py, kDorf394HeimX, kDorf394HeimY,
                           kDorf394HeimR * 1.5f))
            st->latch = 0; // Hysterese: erst Austritt entsperrt neu
        if (st->cooldown <= 0.0f && !st->latch
            && dorf394InZone(px, py, kDorf394HeimX, kDorf394HeimY,
                             kDorf394HeimR)) {
            st->stage = DM394_DIALOG_HEIM;
            st->latch = 1;
            return DM394_EV_OPEN_HEIM;
        }
        return DM394_EV_NONE;
    }

    if (st->stage == DM394_GO_BANK) {
        st->timeLeft -= dt;
        if (st->timeLeft <= 0.0f) {
            st->stage = DM394_IDLE;
            st->choice = DM394_CHOICE_NONE;
            st->timeLeft = 0.0f;
            st->cooldown = kDorf394AbklingZeit;
            st->latch = 0;
            return DM394_EV_EXPIRED;
        }
        if (!dorf394InZone(px, py, kDorf394BankX, kDorf394BankY,
                           kDorf394BankR * 1.5f))
            st->latch = 0;
        if (!st->latch
            && dorf394InZone(px, py, kDorf394BankX, kDorf394BankY,
                             kDorf394BankR)) {
            st->stage = DM394_DIALOG_BANK;
            st->latch = 1;
            return DM394_EV_OPEN_BANK;
        }
        return DM394_EV_NONE;
    }

    // DM394_RETURN: gleiche Uhr, Ziel ist wieder die Heimzone.
    st->timeLeft -= dt;
    if (st->timeLeft <= 0.0f) {
        st->stage = DM394_IDLE;
        st->choice = DM394_CHOICE_NONE;
        st->timeLeft = 0.0f;
        st->cooldown = kDorf394AbklingZeit;
        st->latch = 0;
        return DM394_EV_EXPIRED;
    }
    if (dorf394InZone(px, py, kDorf394HeimX, kDorf394HeimY, kDorf394HeimR)) {
        st->stage = DM394_DONE; // Schluessig vor der Auszahlung
        st->paid = 1;
        st->timeLeft = 0.0f;
        return DM394_EV_PAY;
    }
    return DM394_EV_NONE;
}

#endif // GTA_DORF_MISSION394_H

// play469_stempel_data.h - erzeugt von stempel/gen_stempel.py aus
// stempel/stempel_story.json. Nicht von Hand aendern, Quelle ist die JSON.
// ASCII-transliteriert (ae/oe/ue/ss), C++98, nur statische Daten.
#ifndef PLAY469_STEMPEL_DATA_H
#define PLAY469_STEMPEL_DATA_H

struct StempelAkteData {
    int id;
    const char *titel;
    const char *beschreibung;
    const char *eroeffnungstext;
};

struct StempelEndingData {
    const char *id;
    const char *titel;
    int geheim;
    const char *text;
};

struct StempelFigurData {
    const char *id;
    const char *name;
    const char *rolle;
    const char *beschreibung;
    const char *sprachstil;
    int typischeStufe;
};

struct StempelGeneratorData {
    const char *id;
    const char *name;
    int startpreis;
    int maxStufe;
};

struct StempelSkillData {
    const char *baum;
    const char *name;
};

struct StempelSchimpfwortData {
    const char *id;
    const char *name;
    int level;
    int priority;
    const char *woerter; // kommagetrennt, ohne Kommas in den Woertern selbst
};

enum { STEMPEL_EVENT_STORY = 0, STEMPEL_EVENT_BOSS = 1,
         STEMPEL_EVENT_KARTE = 2, STEMPEL_EVENT_SCHWELLE = 3 };

struct StempelEventData {
    const char *id;
    int akt;
    int art; // STEMPEL_EVENT_*
    const char *titel;
    const char *sprecher;
    const char *textStufe0;
    const char *textStufe1;
    const char *textStufe2;
    int optionenAnzahl;
};

struct StempelOptionData {
    const char *eventId;
    const char *text;
    int geld;
    int ruf;
    int chaos;
    int leichen;
    int papiere;
    int betten;
    int bewohner;
    int gewaltpegel;
    const char *flags; // Semikolon-getrennt, leer wenn keine
};

struct StempelUpgradeData {
    const char *id;
    const char *name;
    const char *effekt;
    const char *nebenwirkung;
};

static const int STEMPEL_AKTE_ANZAHL = 8;
static const int STEMPEL_ENDING_ANZAHL = 5;
static const int STEMPEL_FIGUREN_ANZAHL = 12;
static const int STEMPEL_SCHIMPFWORT_ANZAHL = 3;
static const int STEMPEL_GENERATOREN_ANZAHL = 8;
static const int STEMPEL_SKILLS_ANZAHL = 20;
static const int STEMPEL_EVENTS_ANZAHL = 43;
static const int STEMPEL_OPTIONEN_ANZAHL = 129;
static const int STEMPEL_UPGRADES_ANZAHL = 6;

// Startwerte und Balance-Konstanten (Quelle: balance in der JSON).
static const int STEMPEL_START_GELD = 200;
static const int STEMPEL_START_BETTEN = 4;
static const int STEMPEL_START_BEWOHNER = 0;
static const int STEMPEL_START_RUF = 50;
static const int STEMPEL_START_CHAOS = 10;
static const int STEMPEL_START_LEICHEN = 0;
static const float STEMPEL_KOPFPAUSCHALE = 0.25f; // Euro pro Sekunde und Bewohner
static const int STEMPEL_STEUERWOCHE_SEKUNDEN = 180;
static const int STEMPEL_STEUERWOCHE_EURO_JE_BEWOHNER = 25;
static const float STEMPEL_AKTENSTAU_SCHWELLE = 0.20f;
static const float STEMPEL_AKTENSTAU_STRAFE = 0.10f;
static const int STEMPEL_AKTENSTAU_RUF_MALUS = -3;
static const float STEMPEL_PERSONAL_KOSTEN_FAKTOR = 1.16f;
static const int STEMPEL_PERSONAL_MAX_STUFE = 10;
static const int STEMPEL_BETTEN_STARTPREIS = 80;
static const float STEMPEL_BETTEN_FAKTOR = 1.28f;
static const int STEMPEL_PRESTIGE_AKTE_AB = 6;
static const int STEMPEL_PRESTIGE_UMSATZ_AB = 1000000;
static const int STEMPEL_PRESTIGE_EINNAHMEN_JE_PUNKT_PROZENT = 4;
static const int STEMPEL_PRESTIGE_STARTBETT_ALLE = 5;
static const int STEMPEL_OFFLINE_MAX_STUNDEN = 8;
static const float STEMPEL_OFFLINE_ERTRAG = 0.50f;
static const int STEMPEL_OFFLINE_UPGRADE_STUNDEN = 24;
static const float STEMPEL_OFFLINE_UPGRADE_ERTRAG = 1.00f;
// Schwellen: Ruf unter MEUTE = Meute, ueber SPENDEN = Spenden; Chaos ab
// SKANDAL loest Skandal-Events aus, bei CHAOS_RAZZIA kommt das Amt.
static const int STEMPEL_SCHWELLE_RUF_MEUTE = 20;
static const int STEMPEL_SCHWELLE_RUF_SPENDEN = 80;
static const int STEMPEL_SCHWELLE_CHAOS_SKANDAL = 80;
static const int STEMPEL_SCHWELLE_CHAOS_RAZZIA = 100;
static const int STEMPEL_SCHWELLE_LEICHEN_SCHAMANE = 5; // ab mehr als dieser Anzahl
static const int STEMPEL_SCHWELLE_LEICHEN_GESUNDHEITSAMT = 10; // ab mehr als dieser Anzahl

static const StempelAkteData kStempelAkte[STEMPEL_AKTE_ANZAHL] = {
    {0,
     "Willkommen in Hesepe",
     "Vier Wochen Probezeit, vier Betten, ein Stempel. Der Vorgaenger ist weg, "
     "die Muellabfuhr kommt schon fuer 10 Euro, und der erste Beschwerdebrief "
     "liegt bereit.",
     "Du bist der neue Heimleiter von Hesepe. Vier Wochen Probezeit, vier Betten, "
     "null Bewohner, zweihundert Euro. Dein Vorgaenger Herr K. ist verschwunden, "
     "seine letzte Spur fuehrt in den Roulette-Keller. Der Landkreis zahlt pro "
     "Kopf, die Muellabfuhr kommt schon fuer zehn Euro, und der Stempel auf "
     "deinem Schreibtisch wartet auf Arbeit. Willkommen in Hesepe. Der Bus ist "
     "schon wieder weg."},
    {1,
     "Papier frisst Menschen",
     "Frau Kessler fuehrt die Steuerwoche, der Aktenstau waechst, und der "
     "Sachbearbeiter zaehlt Maengel. Wer Papier frisst, muss auch welches liefern.",
     "Frau Kessler hat das Buero uebernommen, bevor du angekommen bist. Sie "
     "fuehrt die Steuerwoche wie einen Gottesdienst und straft jeden Aktenstau, "
     "der ueber zwanzig Prozent steigt. Der Sachbearbeiter des Kreises kommt zum "
     "Audit und zaehlt deine Maengel wie Jahre im Knast. Drei Stueck genuegen "
     "fuer Aerger. Nummer eins hat schon unterschrieben."},
    {2,
     "Integration ist ein dehnbarer Begriff",
     "Deutschkurs, Dorffest und Buergerinitiative. Dein Ruf entscheidet, ob die "
     "Nachbarschaft klatscht oder die Meute anrueckt.",
     "In Hesepe heisst Integration: alle sind dagegen, solange es laut ist. Frau "
     "Mueller fuehrt Buch, das Dorffest braucht Helfer, und dein Ruf entscheidet, "
     "ob Spenden kommen oder die Meute. Waffen-Willi parkt hinter der Halle und "
     "wartet auf Kundschaft. Der Synagogen-Timer am Zaun erinnert dich freundlich "
     "daran, dass manche Uhren nicht rueckwaerts laufen. Hermann steht am "
     "Fenster. Er stand da schon gestern."},
    {3,
     "Bulli, Bullen, Bullshit",
     "Fahrten mit 251 km/h, Leichen im Keller, der Muellwerker als Automatik und "
     "ein Bankkredit, den man bereuen kann.",
     "Der Bulli ist getunt, der TUeV ist bestochen und die Banken schreiben dir "
     "Briefe, die nach Geld riechen. Leichen stapeln sich nur, wenn man nicht "
     "hinsieht, also sieh hin: Der Muellwerker faehrt jetzt automatisch. Die "
     "Wache haelt die Meute auf Abstand, bis sie es nicht mehr tut. Und der "
     "Kredit will zurueck, mit Zinsen, in dieser Reihenfolge."},
    {4,
     "Nacht der Wache",
     "Nachtwache, ein Schuss am Checkpoint und Hermanns Gebiss. Der Gewaltpegel "
     "steigt, wenn du nicht schlaefst.",
     "Nachts gehoert das Heim denen, die wach bleiben. Irgendwo am Checkpoint "
     "faellt ein Schuss und jemand ruft Staatsbuerger, als waere das ein "
     "Passwort. Hermann zeigt sein Gebiss und meint es ernst. Deine Waffen machen "
     "alles schneller und nichts besser. Die Meute kommt nachts in Wellen, und "
     "der Boss wartet schon am Zaun."},
    {5,
     "Rausch & Auferstehung",
     "Bierpreis-Krise, Brandstiftung im Bettensaal und Roulette im Keller. Der "
     "Schamane hat einen Kater und die Geister Schichtdienst.",
     "Der Bierpreis steigt, die Betten brennen und im Keller dreht sich das "
     "Roulette wie ein schlecht gewarteter Ventilator. Der Schamane hat einen "
     "Kater und trotzdem mehr Toten als du Bewohner. Herr K. laesst von sich "
     "hoeren, was man von ihm hoeren kann. Wer hier auferstehen will, braucht "
     "drei Runden Glueck und einen starken Magen."},
    {6,
     "Die Amtsperiode",
     "Landrat Dr. Bornemann will ein Outlet, du willst bleiben. Prestige, "
     "Beamtenpunkte und ein Wahlkampf, der nicht deiner ist.",
     "Landrat Dr. Bornemann laechelt und zeigt dir das Outlet auf dem Lageplan. "
     "Zu gross zum Schliessen, sagt er, und meint: zu gross zum Aufgeben fuer "
     "ihn. Ab jetzt zaehlt die Amtsperiode: Prestige, Beamtenpunkte, ein "
     "Amtsbonus oder ein Fluch, gewuerfelt wie ein Los. Der Landrat wartet mit "
     "Anhoerung, Wahlkampf und Steuerpruefung. Drei Akten, ein Gegner, null "
     "Freundlichkeit."},
    {7,
     "Too big to fail",
     "Massenankunft, Abschiebe-Bus, Kirchenasyl und ein Toiletten-Notstand fuer "
     "die Ewigkeit. Am Ende zaehlt nur noch der letzte Stempel.",
     "Der Bus kommt voll an und faehrt leer ab, oder umgekehrt, das entscheidet "
     "jetzt du. Die Gemeinde will Kirchenasyl, die Toiletten rufen nach dem "
     "Notstand und Herr K. steht als Geist im Flur und wartet auf seinen Satz. "
     "Die finale Steuerwoche zaehlt alles: Ruf, Chaos, Leichen, Papiere. Danach "
     "faellt der letzte Stempel und das Heim gehoert der Geschichte oder der "
     "Bilanz."},
};

static const StempelEndingData kStempelEndings[STEMPEL_ENDING_ANZAHL] = {
    {"musterheim_hesepe",
     "Musterheim Hesepe",
     0,
     "Der Landkreis haengt dir eine Plakette an die Tuer: Musterheim Hesepe. Frau "
     "Mueller schreibt einen freundlichen Brief. Es gibt ihn. Der Stempel ruht "
     "zufrieden auf dem dritten Blatt, und selbst die Muellabfuhr faehrt diesmal "
     "langsam vorbei, aus Respekt."},
    {"asylcare_se",
     "AsylCare SE",
     0,
     "Die Holding kauft dich, deine Liste und deine Leichen im selben Paket. Aus "
     "dem Heim wird AsylCare SE, aus dir wird ein Posten in der Bilanz. Der Ruf "
     "ist unter vierzig, der Gewinn ist es nicht. Der Stempel bekommt ein "
     "Firmenlogo und darf weiterstempeln, jetzt mit Unterschrift."},
    {"endstation_hesepe",
     "Endstation Hesepe",
     0,
     "Das Heim brennt und wird als Erlebnis-Outlet neu eroeffnet. Fuehrungen "
     "laufen durch den Bettensaal, der Rauchgeruch gehoert zum Konzept. Chaos "
     "ueber neunzig oder zehn Leichen: Irgendwas davon war unvermeidlich. Der "
     "letzte Stempel verkohlt mit Stil."},
    {"der_leere_bus",
     "Der leere Bus",
     0,
     "Fast alle sind abgeschoben, der Bus faehrt leer durch Hesepe und die "
     "Verwaltungskosten laufen weiter, Monat fuer Monat. Ein Heim ohne Bewohner, "
     "ein Stempel ohne Papier, ein Budget ohne Ende. Der Busfahrer nickt dir zu. "
     "Er hat schon wieder Feierabend."},
    {"hermann",
     "Hermann",
     1,
     "Sieben Begegnungen und jedes Mal stand er schon da. Landrat oder Busfahrer "
     "oder beides: Hermann war der Mann, der alles gesehen hat, bevor es passiert "
     "ist. Am Ende steigt er in den Bus, schliesst die Tuer und der Stempel "
     "faellt von allein. Das Heim bleibt. Er geht. Oder umgekehrt."},
};

static const StempelFigurData kStempelFiguren[STEMPEL_FIGUREN_ANZAHL] = {
    {"herr_k", "Herr K.",
     "Vorgaenger als Heimleiter, seit Wochen verschwunden",
     "Letzte Spur: der Roulette-Keller. Taucht spaeter nur noch als Geruecht, als "
     "Schatten auf der Treppe und schliesslich als Geist auf.",
     "Frueher: muede Amtssprache. Als Geist: erstaunlich gelassen, als haette er "
     "den Keller nie verlassen.",
     1},
    {"landrat_bornemann", "Landrat Dr. Bornemann",
     "Landrat des Kreises, Auftraggeber und Druckquelle",
     "Will aus Hesepe ein Outlet machen und das Heim zu gross zum Schliessen. "
     "Laechelt, wenn er droht, und droht, wenn er laechelt.",
     "Glattes Behoerdendeutsch mit Drohungen im Nebensatz. Beleidigt nie laut, "
     "immer mit Aktenzeichen.",
     1},
    {"frau_mueller", "Frau Mueller",
     "Vorsitzende der Buergerinitiative",
     "Will Ruhe im Ort und fuehrt Buch ueber jeden Verstoss: Laerm, Muell, zu "
     "viele Lichter nachts. Ihr Beschwerdebrief ist das erste Event.",
     "Sachlich, penibel, unermuedlich. Schimpft nur in der zweiten Stufe und auch "
     "da wie ein Protokoll.",
     0},
    {"frau_kessler", "Frau Kessler",
     "Leiterin der Verwaltung, Hueterin der Steuerwoche",
     "Hat das Formular erfunden, mit dem man Formulare beantragt. Ohne sie laeuft "
     "keine Steuerwoche und kein Bescheid.",
     "Kurz, trocken, ohne ein ueberfluessiges Wort. Flucht selten, aber wenn, "
     "dann sitzt es.",
     1},
    {"hermann", "Hermann",
     "Der Mann, der ueberall ist",
     "Man sieht ihn am Zaun, am Kellerfenster, an der Bushaltestelle. Niemand "
     "weiss, ob er Landrat, Busfahrer oder beides war. Sieben Begegnungen fuehren "
     "zum geheimen Ending.",
     "Sagt fast nichts. Ein Satz, dann ist er gegangen. Die anderen reden danach "
     "leiser.",
     1},
    {"waffen_willi", "Waffen-Willi",
     "Haendler, Werkstatt und Geruecht im selben Zelt",
     "Verkauft, was das Gesetz nicht kennt, und repariert, was nicht kaputt sein "
     "duerfte. Seine Preise steigen mit deinem Ruf.",
     "Laut, jovial, geschaeftig. Flucht wie ein Marktstand, rechnet wie ein Notar.",
     2},
    {"schamane", "Schamane",
     "Geisterschicht fuer Leichen und Keller",
     "Arbeitslose Geister werden bei ihm Zeilenweise abgebaut. Manchmal hat er "
     "einen Kater, manchmal Besuch von drueben.",
     "Ruhig, bildhaft, leicht verkatert. Behandelt Tote wie Ueberstunden.",
     1},
    {"praktikant_kevin", "Praktikant Kevin",
     "Billigste Arbeitskraft des Hauses (25 Euro)",
     "Kann alles zum ersten Mal und nichts zum zweiten Mal richtig. Fuer 25 Euro "
     "allerdings: ein Geschenk an jeden Haushalt.",
     "Eifrig, planlos, erstaunlich unerschuetterlich. Lernt durch Schaden.",
     1},
    {"sachbearbeiter", "Sachbearbeiter",
     "Pruefer des Kreises, Herr ueber Aktenstau und Audit",
     "Kommt zur Steuerwoche mit Stift, Waage und Ermahnungen. Zaehlt Maengel, "
     "nicht Menschen. Sein Audit entscheidet ueber Akte 1.",
     "Paragraphen-Deutsch, hoeflich und gnadenlos. Beschwerdebriefe formuliert er "
     "als Dienstaufsichtsbeschwerde gegen sich selbst.",
     1},
    {"muellmann", "Muellmann",
     "Muellabfuhr, Parkplatz und letzte Fahrt",
     "Faehrt fuer 10 Euro, was sonst keiner faehrt. Brummt, laedt, ist weg. "
     "Sparabo-Kunden bekommen ihn manchmal betrunken.",
     "Knapp, derb, ehrlich. Sagt, was Sache ist, und ist dann schon wieder im "
     "Auto.",
     2},
    {"busfahrer", "Busfahrer",
     "Faehrt an, wartet, faehrt ab",
     "Der einzige Mensch in Hesepe, den niemand beleidigt. Er ist immer schon "
     "weg, bevor es laut werden kann.",
     "Sagt nur: Tuer zu, Abfahrt, naechste Haltestelle. Mehr muss niemand wissen.",
     0},
    {"erzaehler", "Erzaehler",
     "Sachlich-fiese Erzaehlstimme",
     "Berichtet aus der Dienststube des Schicksals. Kein Mitleid, kein Lob, nur "
     "Feststellungen mit Aktenzeichen.",
     "Trocken, kurz, ohne ein Schimpfwort. Die Figuren fluchen selbst, er "
     "protokolliert.",
     1},
};

static const StempelSchimpfwortData kStempelSchimpfwortstufen[STEMPEL_SCHIMPFWORT_ANZAHL] = {
    {"presse", "Fuer die Presse",
     0, 0,
     "Mist,Quatsch,Aergernis,Unverschaemtheit,Zumwinkel,Kaltschnaeuzigkeit"},
    {"asylheim", "Asylheim",
     1, 1,
     "Scheisse,Arschloch,Wichser,Hurensohn,Bastard,Dreckspack,Spast,Missgeburt"},
    {"vollgas", "Vollgas",
     2, 2,
     "Kanake,Zigeuner,Kartoffel,Fotze,Nutte,Parasit,Sozialschmarotzer,Wirtschaftsf"
     "luechtling"},
};

static const StempelGeneratorData kStempelGeneratoren[STEMPEL_GENERATOREN_ANZAHL] = {
    {"praktikant_kevin", "Praktikant Kevin",
     25, 10},
    {"kuechenhilfe", "Kuechenhilfe",
     80, 10},
    {"putzkraft", "Putzkraft",
     120, 10},
    {"sicherheitskraft", "Sicherheitskraft",
     180, 10},
    {"sachbearbeiter", "Sachbearbeiter",
     220, 10},
    {"muellwerker", "Muellwerker",
     500, 10},
    {"schamane", "Schamane",
     2500, 10},
    {"amtssimulator_2000", "Amtssimulator 2000",
     50000, 10},
};

static const StempelSkillData kStempelSkills[STEMPEL_SKILLS_ANZAHL] = {
    {"Buerokratie", "Stempel-Salve"},
    {"Buerokratie", "Kettenduldung"},
    {"Buerokratie", "Aktenvernichter"},
    {"Buerokratie", "Fax aus der Hoelle"},
    {"Buerokratie", "Beamtenstatus"},
    {"Kueche & Hygiene", "Pansen-Pampe"},
    {"Kueche & Hygiene", "Schnitzel-Diplomatie"},
    {"Kueche & Hygiene", "Duschvorhang"},
    {"Kueche & Hygiene", "Toiletten-Notstand"},
    {"Kueche & Hygiene", "Kaffee statt Deutschkurs"},
    {"Sicherheit & Gewalt", "Stock & Knoblauch"},
    {"Sicherheit & Gewalt", "Klappe zu Affe tot"},
    {"Sicherheit & Gewalt", "Rasiermesser-Ritual"},
    {"Sicherheit & Gewalt", "Waffen-Willi-Rabatt"},
    {"Sicherheit & Gewalt", "Sprengwesten-Notknopf"},
    {"Rausch & Aberglaube", "Bierpreis-Deckel"},
    {"Rausch & Aberglaube", "Kippenpause"},
    {"Rausch & Aberglaube", "Roulette-Abend"},
    {"Rausch & Aberglaube", "Schamanen-Schicht"},
    {"Rausch & Aberglaube", "Geister-Kantine"},
};

static const StempelUpgradeData kStempelUpgrades[STEMPEL_UPGRADES_ANZAHL] = {
    {"muellabfuhr_sparabo", "Muellabfuhr-Sparabo",
     "Abholung 10 auf 5 Euro verbilligt.",
     "Die Muellabfuhr kommt manchmal betrunken. Ladung und Uhrzeit werden zum "
     "Gluecksspiel."},
    {"billigschnitzel_pansen_pampe", "Billigschnitzel \"Pansen-Pampe\"",
     "Kuechenkosten minus 50 Prozent.",
     "Ruf minus 1 je Steuerwoche. Die Bewohner merken den Unterschied vor der "
     "Pruefung."},
    {"bulli_tuning_251", "Bulli-Tuning 251 km/h",
     "Lieferumsatz plus 100 Prozent.",
     "Unfallchance plus 10 Prozent. Der Bulli faehrt jetzt schneller, als der "
     "TUeV lesen kann."},
    {"sprengwesten_notknopf", "Sprengwesten-Notknopf",
     "Opfert einen Bewohner und richtet grossen Schaden bei der Meute an.",
     "Ruf minus 10, Chaos plus 10. Die Bilanz luegt danach in beide Richtungen."},
    {"bierpreis_deckel", "Bierpreis-Deckel",
     "Produktion plus 15 Prozent, weil alle ruhiger sind.",
     "Mehr Rausch, mehr Pruegeleien. Die Nachtschicht dankt es nicht."},
    {"brandschutz_egal", "Brandschutz? Egal",
     "Aufraeumkosten stark gesenkt.",
     "Brandstiftung wird wahrscheinlicher. Der Keller kennt jetzt Abkuerzungen."},
};

static const StempelEventData kStempelEvents[STEMPEL_EVENTS_ANZAHL] = {
    {"erster_beschwerdebrief", 0, 0,
     "Der erste Beschwerdebrief", "Frau Mueller",
     "Frau Mueller bittet hoeflich um Ruhe, Lichtreduktion und einen sauberen "
     "Gehweg. Sie zaehlt ihre Punkte ruhig auf und bittet um Antwort innerhalb "
     "einer Woche.",
     "Sehr geehrte Heimleitung, schreibt Frau Mueller von der Buergerinitiative. "
     "Nachts brennt Licht, morgens ist der Gehweg dreckig, und der Bus haelt zu "
     "lange. Sie zaehlt alles auf, Punkt fuer Punkt, als waere das Heim eine "
     "einzige Baustelle mit Unterschrift. Es ist der erste von vielen Briefen. Er "
     "wird nicht besser.",
     "Frau Mueller schreibt, das sei ja wohl die reinste Scheissbude, Licht die "
     "ganze Nacht, Dreck auf dem Gehweg, und wer zum Teufel halte da an. Punkt "
     "fuer Punkt steht es da, und ganz unten: Dreckspack antwortet gefaelligst.",
     3},
    {"erste_leichenabholung", 0, 0,
     "Abholung fuer zehn Euro", "Muellmann",
     "Jemand liegt auf dem Flur und steht nicht auf. Die Muellabfuhr kommt fuer "
     "zehn Euro, der Muellmann laedt ohne Fragen und ohne Blick. Das Protokoll "
     "sagt: Abholung erledigt. Der Stempel sagt: Fall geschlossen. In Hesepe ist "
     "das kein Skandal, das ist Logistik.",
     "Jemand liegt auf dem Flur und steht nicht auf. Die Muellabfuhr kommt fuer "
     "zehn Euro, der Muellmann laedt ohne Fragen und ohne Blick. Das Protokoll "
     "sagt: Abholung erledigt. Der Stempel sagt: Fall geschlossen. In Hesepe ist "
     "das kein Skandal, das ist Logistik.",
     "Jemand liegt auf dem Flur und steht nicht auf. Die Muellabfuhr kommt fuer "
     "zehn Euro, der Muellmann laedt ohne Fragen und ohne Blick. Das Protokoll "
     "sagt: Abholung erledigt. Der Stempel sagt: Fall geschlossen. In Hesepe ist "
     "das kein Skandal, das ist Logistik.",
     3},
    {"kessler_steuerschreiben", 1, 0,
     "Frau Kessler ruft zur Steuerwoche", "Frau Kessler",
     "Frau Kessler erklaert die Steuerwoche in elf Saetzen, von denen jeder ein "
     "eigenes Formular verdient. Alle drei Minuten zaehlt der Kreis deine "
     "Bewohner, zahlt 25 Euro pro Kopf und prueft die Papiere. Sauber gibt Bonus, "
     "Stau gibt Strafe. Am Ende sagt sie: Der Rest ist Ihre Akte. Sie bleibt an "
     "der Tuer stehen, bis du nickst.",
     "Frau Kessler erklaert die Steuerwoche in elf Saetzen, von denen jeder ein "
     "eigenes Formular verdient. Alle drei Minuten zaehlt der Kreis deine "
     "Bewohner, zahlt 25 Euro pro Kopf und prueft die Papiere. Sauber gibt Bonus, "
     "Stau gibt Strafe. Am Ende sagt sie: Der Rest ist Ihre Akte. Sie bleibt an "
     "der Tuer stehen, bis du nickst.",
     "Frau Kessler erklaert die Steuerwoche in elf Saetzen, von denen jeder ein "
     "eigenes Formular verdient. Alle drei Minuten zaehlt der Kreis deine "
     "Bewohner, zahlt 25 Euro pro Kopf und prueft die Papiere. Sauber gibt Bonus, "
     "Stau gibt Strafe. Am Ende sagt sie: Der Rest ist Ihre Akte. Sie bleibt an "
     "der Tuer stehen, bis du nickst.",
     3},
    {"audit_drei_maengel", 1, 1,
     "Audit mit drei Maengeln", "Sachbearbeiter",
     "Der Sachbearbeiter zaehlt die Maengel ruhig auf und bittet um Nachbesserung "
     "bis zur naechsten Steuerwoche. Er bleibt freundlich und unerbittlich "
     "zugleich.",
     "Der Sachbearbeiter des Kreises steht im Flur und zaehlt. Mangel eins: "
     "Aktenstau ueber zwanzig Prozent. Mangel zwei: Ruf unter fuenfzig. Mangel "
     "drei: eine Leiche zu lange auf dem Weg. Er schreibt sie auf, ohne mit der "
     "Wimper zu zucken. Drei Maengel heisst Nachbesserung vor der naechsten "
     "Steuerwoche, sonst wird aus dem Audit ein Verfahren.",
     "Der Sachbearbeiter zaehlt deine Scheissarbeit laut vor: Stau bis zur Decke, "
     "Ruf im Keller, Leiche auf dem Flur. Drei Maengel, Arschloch. Unterschreib "
     "und mach die Bude sauber, sonst macht es der Kreis fuer dich, teurer.",
     3},
    {"aktenstau_krise", 1, 3,
     "Der Stau waechst", "Sachbearbeiter",
     "Ueber zwanzig Prozent deiner Akten warten auf einen Stempel, der nicht "
     "kommt. Die naechste Steuerwoche kuerzt zehn Prozent und drei Rufpunkte. Der "
     "Stapel auf dem Schreibtisch waechst Kippstufe um Kippstufe. Frau Kessler "
     "sagt nichts. Das ist ihr lautester Satz.",
     "Ueber zwanzig Prozent deiner Akten warten auf einen Stempel, der nicht "
     "kommt. Die naechste Steuerwoche kuerzt zehn Prozent und drei Rufpunkte. Der "
     "Stapel auf dem Schreibtisch waechst Kippstufe um Kippstufe. Frau Kessler "
     "sagt nichts. Das ist ihr lautester Satz.",
     "Ueber zwanzig Prozent deiner Akten warten auf einen Stempel, der nicht "
     "kommt. Die naechste Steuerwoche kuerzt zehn Prozent und drei Rufpunkte. Der "
     "Stapel auf dem Schreibtisch waechst Kippstufe um Kippstufe. Frau Kessler "
     "sagt nichts. Das ist ihr lautester Satz.",
     3},
    {"buergerinitiative", 2, 0,
     "Die Buergerinitiative tagt", "Frau Mueller",
     "Die Buergerinitiative Hesepe tagt im Gemeindehaus und hat nur ein Thema: "
     "dein Heim. Frau Mueller fuehrt das Protokoll, zaehlt Laerm, Licht und "
     "Fremde und verspricht, jeden Verstoss an den Landkreis zu melden. Sie ist "
     "nicht dein Feind. Sie ist etwas Schlimmeres: geduldig, organisiert und "
     "ungefaehr zwanzig Leute stark.",
     "Die Buergerinitiative Hesepe tagt im Gemeindehaus und hat nur ein Thema: "
     "dein Heim. Frau Mueller fuehrt das Protokoll, zaehlt Laerm, Licht und "
     "Fremde und verspricht, jeden Verstoss an den Landkreis zu melden. Sie ist "
     "nicht dein Feind. Sie ist etwas Schlimmeres: geduldig, organisiert und "
     "ungefaehr zwanzig Leute stark.",
     "Die Buergerinitiative Hesepe tagt im Gemeindehaus und hat nur ein Thema: "
     "dein Heim. Frau Mueller fuehrt das Protokoll, zaehlt Laerm, Licht und "
     "Fremde und verspricht, jeden Verstoss an den Landkreis zu melden. Sie ist "
     "nicht dein Feind. Sie ist etwas Schlimmeres: geduldig, organisiert und "
     "ungefaehr zwanzig Leute stark.",
     3},
    {"meute_warnung", 2, 3,
     "Ruf unter zwanzig", "Erzaehler",
     "Dein Ruf ist gesunken. Am Ortsrand versammeln sich Leute, die Unruhe "
     "versprechen. Halte den Ruf ueber zwanzig oder rechne mit Aerger.",
     "Dein Ruf ist unter zwanzig gefallen. Am Ortsrand versammeln sich die ersten "
     "Gesichter vom Stammtisch, die Fackeln sind noch aus, aber die Stimmung ist "
     "an. In Hesepe nennt man das die Meute. Sie kommt, wenn der Anstand geht, "
     "und sie geht erst wieder, wenn es ihr zu langweilig oder zu teuer wird.",
     "Ruf unter zwanzig, du Dreckspack. Am Zaun stehen sie schon, die Meute, und "
     "sie haben Bock. Bring den Ruf hoch oder schick Willi los, du Arschloch.",
     3},
    {"waffen_willi_erstbesuch", 2, 0,
     "Waffen-Willi parkt hinter der Halle", "Waffen-Willi",
     "Hinter der Halle steht ein Zelt, davor Waffen-Willi mit einem Laecheln wie "
     "ein Preisschild. Er verkauft, was der Landkreis nicht kennt, und repariert, "
     "was keiner reparieren duerfte. Dein Ruf entscheidet seinen Preis. Er sagt: "
     "Fuer Freunde immer. Dann schaut er auf deine Akte.",
     "Hinter der Halle steht ein Zelt, davor Waffen-Willi mit einem Laecheln wie "
     "ein Preisschild. Er verkauft, was der Landkreis nicht kennt, und repariert, "
     "was keiner reparieren duerfte. Dein Ruf entscheidet seinen Preis. Er sagt: "
     "Fuer Freunde immer. Dann schaut er auf deine Akte.",
     "Hinter der Halle steht ein Zelt, davor Waffen-Willi mit einem Laecheln wie "
     "ein Preisschild. Er verkauft, was der Landkreis nicht kennt, und repariert, "
     "was keiner reparieren duerfte. Dein Ruf entscheidet seinen Preis. Er sagt: "
     "Fuer Freunde immer. Dann schaut er auf deine Akte.",
     3},
    {"synagogen_timer", 2, 0,
     "Der Synagogen-Timer", "Erzaehler",
     "Am Zaun haengt eine Uhr, die keiner aufgehaengt haben will. Sie zaehlt "
     "runter, wenn am Ort Aerger droht, und sie zaehlt fuer alle gleich. Manche "
     "Nachbarn stellen sich danach den Wecker, manche die Taschenlampe. Du "
     "stempelst weiter. Die Uhr stoert sich nicht daran, und das ist das "
     "Beunruhigendste an ihr.",
     "Am Zaun haengt eine Uhr, die keiner aufgehaengt haben will. Sie zaehlt "
     "runter, wenn am Ort Aerger droht, und sie zaehlt fuer alle gleich. Manche "
     "Nachbarn stellen sich danach den Wecker, manche die Taschenlampe. Du "
     "stempelst weiter. Die Uhr stoert sich nicht daran, und das ist das "
     "Beunruhigendste an ihr.",
     "Am Zaun haengt eine Uhr, die keiner aufgehaengt haben will. Sie zaehlt "
     "runter, wenn am Ort Aerger droht, und sie zaehlt fuer alle gleich. Manche "
     "Nachbarn stellen sich danach den Wecker, manche die Taschenlampe. Du "
     "stempelst weiter. Die Uhr stoert sich nicht daran, und das ist das "
     "Beunruhigendste an ihr.",
     3},
    {"hermann_01", 2, 0,
     "Hermann am Fenster", "Hermann",
     "Hermann steht am Fenster deiner Dienststube und schaut rein, als waere er "
     "der Hausherr. Er sagt einen Satz: Der Bus kommt gleich. Dann ist er weg. "
     "Der Bus kommt auch gleich, das stimmt sogar. Nur warum er das wusste, "
     "weisst du erst beim siebten Mal.",
     "Hermann steht am Fenster deiner Dienststube und schaut rein, als waere er "
     "der Hausherr. Er sagt einen Satz: Der Bus kommt gleich. Dann ist er weg. "
     "Der Bus kommt auch gleich, das stimmt sogar. Nur warum er das wusste, "
     "weisst du erst beim siebten Mal.",
     "Hermann steht am Fenster deiner Dienststube und schaut rein, als waere er "
     "der Hausherr. Er sagt einen Satz: Der Bus kommt gleich. Dann ist er weg. "
     "Der Bus kommt auch gleich, das stimmt sogar. Nur warum er das wusste, "
     "weisst du erst beim siebten Mal.",
     3},
    {"hermann_02", 3, 0,
     "Hermann am Kellerfenster", "Hermann",
     "Zum zweiten Mal steht Hermann am Kellerfenster und schaut auf die "
     "Leichenliste, die du nie aufgehaengt hast. Er nickt, als haette er sie "
     "gelesen, und sagt: Noch drei. Dann ist er weg. Du hast nichts gesagt. Der "
     "Keller war leer und trotzdem voll, was genau das Problem war.",
     "Zum zweiten Mal steht Hermann am Kellerfenster und schaut auf die "
     "Leichenliste, die du nie aufgehaengt hast. Er nickt, als haette er sie "
     "gelesen, und sagt: Noch drei. Dann ist er weg. Du hast nichts gesagt. Der "
     "Keller war leer und trotzdem voll, was genau das Problem war.",
     "Zum zweiten Mal steht Hermann am Kellerfenster und schaut auf die "
     "Leichenliste, die du nie aufgehaengt hast. Er nickt, als haette er sie "
     "gelesen, und sagt: Noch drei. Dann ist er weg. Du hast nichts gesagt. Der "
     "Keller war leer und trotzdem voll, was genau das Problem war.",
     3},
    {"bulli_251", 3, 2,
     "Bulli-Tuning auf 251", "Waffen-Willi",
     "Waffen-Willi bietet dir Tuning auf 251 km/h an. Der Bulli liefert doppelt, "
     "faehrt aber auch doppelt so oft gegen irgendwas. Seine Werkstatt riecht "
     "nach Benzin und Versprechen. Er sagt: Schnell ist sicher, wenn alle anderen "
     "langsam sind. Das stimmt zur Haelfte.",
     "Waffen-Willi bietet dir Tuning auf 251 km/h an. Der Bulli liefert doppelt, "
     "faehrt aber auch doppelt so oft gegen irgendwas. Seine Werkstatt riecht "
     "nach Benzin und Versprechen. Er sagt: Schnell ist sicher, wenn alle anderen "
     "langsam sind. Das stimmt zur Haelfte.",
     "Waffen-Willi bietet dir Tuning auf 251 km/h an. Der Bulli liefert doppelt, "
     "faehrt aber auch doppelt so oft gegen irgendwas. Seine Werkstatt riecht "
     "nach Benzin und Versprechen. Er sagt: Schnell ist sicher, wenn alle anderen "
     "langsam sind. Das stimmt zur Haelfte.",
     3},
    {"bankkredit", 3, 2,
     "Der Kredit der Kreisbank", "Erzaehler",
     "Die Kreisbank bietet dir einen Kredit, gross genug fuer Betten und Personal "
     "und klein genug fuer Zinsen. Der Berater laechelt wie ein Mann, der "
     "Provisionen zaehlt. Zurueckzahlen musst du bis zur uebernaechsten "
     "Steuerwoche. Das Formular hat elf Seiten. Vier davon sind Zinseszins.",
     "Die Kreisbank bietet dir einen Kredit, gross genug fuer Betten und Personal "
     "und klein genug fuer Zinsen. Der Berater laechelt wie ein Mann, der "
     "Provisionen zaehlt. Zurueckzahlen musst du bis zur uebernaechsten "
     "Steuerwoche. Das Formular hat elf Seiten. Vier davon sind Zinseszins.",
     "Die Kreisbank bietet dir einen Kredit, gross genug fuer Betten und Personal "
     "und klein genug fuer Zinsen. Der Berater laechelt wie ein Mann, der "
     "Provisionen zaehlt. Zurueckzahlen musst du bis zur uebernaechsten "
     "Steuerwoche. Das Formular hat elf Seiten. Vier davon sind Zinseszins.",
     3},
    {"leichenwelle_gesundheitsamt", 3, 3,
     "Leichen ueber zehn zaehlen", "Erzaehler",
     "Ueber zehn Leichen und das Gesundheitsamt meldet sich an. Es will zaehlen, "
     "riechen und protokollieren, in dieser Reihenfolge. Der Schamane waere jetzt "
     "ueber zwanzig Euro Personal wert, inklusive Geisterschicht. Der Muellwerker "
     "kann Automatik, aber er kann keine Akten faelschen. Noch nicht.",
     "Ueber zehn Leichen und das Gesundheitsamt meldet sich an. Es will zaehlen, "
     "riechen und protokollieren, in dieser Reihenfolge. Der Schamane waere jetzt "
     "ueber zwanzig Euro Personal wert, inklusive Geisterschicht. Der Muellwerker "
     "kann Automatik, aber er kann keine Akten faelschen. Noch nicht.",
     "Ueber zehn Leichen und das Gesundheitsamt meldet sich an. Es will zaehlen, "
     "riechen und protokollieren, in dieser Reihenfolge. Der Schamane waere jetzt "
     "ueber zwanzig Euro Personal wert, inklusive Geisterschicht. Der Muellwerker "
     "kann Automatik, aber er kann keine Akten faelschen. Noch nicht.",
     3},
    {"hermann_03", 4, 0,
     "Hermann zeigt sein Gebiss", "Hermann",
     "Dritte Begegnung, Nachtwache, und Hermann laechelt mit einem Gebiss, das in "
     "keine Akte passt. Er sagt: Pass auf den Checkpoint auf. Dann geht er, ohne "
     "den Kopf zu drehen, und die Wache schwoert, er waere nie da gewesen. Am "
     "Checkpoint faellt spaeter genau ein Schuss. Das Protokoll schweigt.",
     "Dritte Begegnung, Nachtwache, und Hermann laechelt mit einem Gebiss, das in "
     "keine Akte passt. Er sagt: Pass auf den Checkpoint auf. Dann geht er, ohne "
     "den Kopf zu drehen, und die Wache schwoert, er waere nie da gewesen. Am "
     "Checkpoint faellt spaeter genau ein Schuss. Das Protokoll schweigt.",
     "Dritte Begegnung, Nachtwache, und Hermann laechelt mit einem Gebiss, das in "
     "keine Akte passt. Er sagt: Pass auf den Checkpoint auf. Dann geht er, ohne "
     "den Kopf zu drehen, und die Wache schwoert, er waere nie da gewesen. Am "
     "Checkpoint faellt spaeter genau ein Schuss. Das Protokoll schweigt.",
     3},
    {"staatsbuerger", 4, 0,
     "Staatsbuerger!", "Erzaehler",
     "Am Checkpoint faellt ein Ruf und ein Schuss. Die Wache ermittelt ruhig "
     "weiter und schreibt alles in den Bericht.",
     "Es ist Nacht am Checkpoint und jemand schreit Staatsbuerger, als waere das "
     "ein Zauberwort. Die Wache haelt inne, der Schuss faellt trotzdem, und "
     "danach ist alles Protokoll. Wer geschossen hat, weiss nur der, der es war. "
     "Wer es war, steht jetzt im Bericht. Die Nacht hat gelernt, dass Worte hier "
     "nichts abfangen.",
     "Staatsbuerger, schreit einer, und dann knallt es trotzdem. Scheissnacht. "
     "Was danach kommt, gehoert der Wache, dem Bericht und dem Anwalt, den du "
     "noch nicht hast.",
     3},
    {"checkpoint_schuss", 4, 0,
     "Der Checkpoint-Schuss", "Sachbearbeiter",
     "Der Schuss vom Checkpoint landet in deiner Akte. Der Sachbearbeiter will "
     "wissen: billig oder teuer, Bewohner oder Staatsbuerger, Absicht oder "
     "Versehen. Schuesse auf Bewohner sind billig, hat er gesagt, mit exakt der "
     "Stimme, mit der man Preise vorliest. Die Antwort entscheidet ueber Ruf, "
     "Geld und Schlaf.",
     "Der Schuss vom Checkpoint landet in deiner Akte. Der Sachbearbeiter will "
     "wissen: billig oder teuer, Bewohner oder Staatsbuerger, Absicht oder "
     "Versehen. Schuesse auf Bewohner sind billig, hat er gesagt, mit exakt der "
     "Stimme, mit der man Preise vorliest. Die Antwort entscheidet ueber Ruf, "
     "Geld und Schlaf.",
     "Der Schuss vom Checkpoint landet in deiner Akte. Der Sachbearbeiter will "
     "wissen: billig oder teuer, Bewohner oder Staatsbuerger, Absicht oder "
     "Versehen. Schuesse auf Bewohner sind billig, hat er gesagt, mit exakt der "
     "Stimme, mit der man Preise vorliest. Die Antwort entscheidet ueber Ruf, "
     "Geld und Schlaf.",
     3},
    {"boss_meute", 4, 1,
     "Boss: Die Meute", "Erzaehler",
     "Die Meute versammelt sich am Zaun. Deine Wache stellt sich ruhig daneben "
     "und bittet um Abstand und Ruhe.",
     "Die Meute steht am Zaun und ist gekommen, um zu bleiben. Fackeln, Stimmen, "
     "Steine im Aermel. Deine Wache zaehlt weniger Leute als die andere Seite, "
     "aber du hast den Zaun, den Bulli und Willi im Ruecken. Wenn du diese Nacht "
     "ueberstehst, gehoert dir der Hof. Wenn nicht, gehoert er denen, die ihn "
     "anzuenden.",
     "Die Meute steht da und groelt. Scheisse, ist das laut. Deine Leute am Zaun "
     "sind weniger, aber sie haben Stoecke und Willi hat was hinterm Ruecken. "
     "Jetzt wird es ernst, du Arschloch.",
     3},
    {"hermann_04", 4, 0,
     "Hermann nach der Welle", "Hermann",
     "Vierte Begegnung, direkt nach der Meute-Nacht. Hermann steht im Hof, als "
     "haette er die ganze Schlacht von der Bank aus beobachtet. Er sagt: Gut "
     "gehalten. Dann nickt er dem Busfahrer zu, den sonst niemand sieht. Zum "
     "ersten Mal fragst du dich, warum er den Busfahrer kennt.",
     "Vierte Begegnung, direkt nach der Meute-Nacht. Hermann steht im Hof, als "
     "haette er die ganze Schlacht von der Bank aus beobachtet. Er sagt: Gut "
     "gehalten. Dann nickt er dem Busfahrer zu, den sonst niemand sieht. Zum "
     "ersten Mal fragst du dich, warum er den Busfahrer kennt.",
     "Vierte Begegnung, direkt nach der Meute-Nacht. Hermann steht im Hof, als "
     "haette er die ganze Schlacht von der Bank aus beobachtet. Er sagt: Gut "
     "gehalten. Dann nickt er dem Busfahrer zu, den sonst niemand sieht. Zum "
     "ersten Mal fragst du dich, warum er den Busfahrer kennt.",
     3},
    {"bierpreis_krise", 5, 2,
     "Die Bierpreis-Krise", "Erzaehler",
     "Bier wird teurer, Stimmung wird kuerzer. Ohne Deckel kippt die Produktion, "
     "mit Deckel kippen die Nachtschichten. Der Bierpreis-Deckel gibt fuenfzehn "
     "Prozent Produktion und nimmt dir dafuer Ruhe, Schlaf und zwei Zaehne aus "
     "dem Zahnputzbecher der Nachtwache.",
     "Bier wird teurer, Stimmung wird kuerzer. Ohne Deckel kippt die Produktion, "
     "mit Deckel kippen die Nachtschichten. Der Bierpreis-Deckel gibt fuenfzehn "
     "Prozent Produktion und nimmt dir dafuer Ruhe, Schlaf und zwei Zaehne aus "
     "dem Zahnputzbecher der Nachtwache.",
     "Bier wird teurer, Stimmung wird kuerzer. Ohne Deckel kippt die Produktion, "
     "mit Deckel kippen die Nachtschichten. Der Bierpreis-Deckel gibt fuenfzehn "
     "Prozent Produktion und nimmt dir dafuer Ruhe, Schlaf und zwei Zaehne aus "
     "dem Zahnputzbecher der Nachtwache.",
     3},
    {"betten_brandstiftung", 5, 2,
     "Brandstiftung im Bettensaal", "Erzaehler",
     "Ein Bett brennt, der Saal riecht nach Kerzenwachs und schlechtem Gewissen. "
     "Brandschutz? Egal waere jetzt billig im Aufraeumen und teuer am Ruf. Die "
     "Bewohner wollen WLAN, Licht und Abstand zum Feuer. In dieser Reihenfolge, "
     "heute Abend.",
     "Ein Bett brennt, der Saal riecht nach Kerzenwachs und schlechtem Gewissen. "
     "Brandschutz? Egal waere jetzt billig im Aufraeumen und teuer am Ruf. Die "
     "Bewohner wollen WLAN, Licht und Abstand zum Feuer. In dieser Reihenfolge, "
     "heute Abend.",
     "Ein Bett brennt, der Saal riecht nach Kerzenwachs und schlechtem Gewissen. "
     "Brandschutz? Egal waere jetzt billig im Aufraeumen und teuer am Ruf. Die "
     "Bewohner wollen WLAN, Licht und Abstand zum Feuer. In dieser Reihenfolge, "
     "heute Abend.",
     3},
    {"hermann_05", 5, 0,
     "Hermann im Roulette-Keller", "Hermann",
     "Fuenfte Begegnung, unten im Keller, wo das Roulette laeuft und Herr K. "
     "zuletzt gesehen wurde. Hermann sitzt am Tisch, als waere die Kugel fuer ihn "
     "gefallen. Er sagt: Drei Runden. Dann geht er, und die Kugel bleibt liegen, "
     "wo sie ist. Kevin schwoert, er haette nie einen Mann gesehen, der so sitzt.",
     "Fuenfte Begegnung, unten im Keller, wo das Roulette laeuft und Herr K. "
     "zuletzt gesehen wurde. Hermann sitzt am Tisch, als waere die Kugel fuer ihn "
     "gefallen. Er sagt: Drei Runden. Dann geht er, und die Kugel bleibt liegen, "
     "wo sie ist. Kevin schwoert, er haette nie einen Mann gesehen, der so sitzt.",
     "Fuenfte Begegnung, unten im Keller, wo das Roulette laeuft und Herr K. "
     "zuletzt gesehen wurde. Hermann sitzt am Tisch, als waere die Kugel fuer ihn "
     "gefallen. Er sagt: Drei Runden. Dann geht er, und die Kugel bleibt liegen, "
     "wo sie ist. Kevin schwoert, er haette nie einen Mann gesehen, der so sitzt.",
     3},
    {"roulette_drei_runden", 5, 1,
     "Boss: Roulette in drei Runden", "Erzaehler",
     "Drei Runden Roulette entscheiden ueber Einsatz und Ruf. Die Kugel laeuft "
     "ruhig und unerbittlich weiter.",
     "Der Roulette-Boss im Keller kennt keine Gnade und keine Pausen. Drei Runden "
     "entscheiden ueber Geld, Ruf und wer den Keller morgens wieder verlaesst. "
     "Die Kugel laeuft rund, die Blicke der Bewohner auch. Wer hier verliert, "
     "zahlt doppelt: einmal im Einsatz, einmal im Ruf.",
     "Drei Runden, du Wichser, und dann ist Schluss mit lustig. Die Kugel dreht "
     "sich, die Bude bebt, und wer verliert, zahlt den ganzen Saal.",
     3},
    {"schamane_kater", 5, 0,
     "Schamane mit Kater", "Schamane",
     "Der Schamane kommt mit Kater, Trommel und mehr Toten im Gepaeck als du in "
     "der Akte. Er bietet Geisterschicht an: Wer nachts Zeilen abarbeitet, spart "
     "morgens Leichen. Sein Kater betrifft nur ihn. Die Geister, sagt er, sind "
     "puenktlicher als dein Personal. Das ist kein Kompliment, das ist "
     "Buchhaltung.",
     "Der Schamane kommt mit Kater, Trommel und mehr Toten im Gepaeck als du in "
     "der Akte. Er bietet Geisterschicht an: Wer nachts Zeilen abarbeitet, spart "
     "morgens Leichen. Sein Kater betrifft nur ihn. Die Geister, sagt er, sind "
     "puenktlicher als dein Personal. Das ist kein Kompliment, das ist "
     "Buchhaltung.",
     "Der Schamane kommt mit Kater, Trommel und mehr Toten im Gepaeck als du in "
     "der Akte. Er bietet Geisterschicht an: Wer nachts Zeilen abarbeitet, spart "
     "morgens Leichen. Sein Kater betrifft nur ihn. Die Geister, sagt er, sind "
     "puenktlicher als dein Personal. Das ist kein Kompliment, das ist "
     "Buchhaltung.",
     3},
    {"sprengweste", 5, 2,
     "Sprengwesten-Notknopf", "Waffen-Willi",
     "Willi zeigt dir den Notknopf fuer den Ernstfall. Ein Druck, ein Bewohner "
     "weniger, die Meute um ein ganzes Feld aermer. Ruf minus zehn, Chaos plus "
     "zehn, Bilanz gelogen in beide Richtungen. Willi sagt: Nur fuer Naechte, in "
     "denen der Zaun nicht reicht. Er hat gesagt, nur fuer solche Naechte.",
     "Willi zeigt dir den Notknopf fuer den Ernstfall. Ein Druck, ein Bewohner "
     "weniger, die Meute um ein ganzes Feld aermer. Ruf minus zehn, Chaos plus "
     "zehn, Bilanz gelogen in beide Richtungen. Willi sagt: Nur fuer Naechte, in "
     "denen der Zaun nicht reicht. Er hat gesagt, nur fuer solche Naechte.",
     "Willi zeigt dir den Notknopf fuer den Ernstfall. Ein Druck, ein Bewohner "
     "weniger, die Meute um ein ganzes Feld aermer. Ruf minus zehn, Chaos plus "
     "zehn, Bilanz gelogen in beide Richtungen. Willi sagt: Nur fuer Naechte, in "
     "denen der Zaun nicht reicht. Er hat gesagt, nur fuer solche Naechte.",
     3},
    {"hermann_06", 6, 0,
     "Hermann und der Landrat", "Hermann",
     "Sechste Begegnung, jetzt steht Hermann neben dem Landratsplakat und schaut "
     "dich an wie ein Spiegel. Er sagt: Zwei Chefs, ein Bus. Dann geht er, und "
     "das Plakat nickt fast mit. Der Landrat weiss von nichts. Oder er weiss von "
     "allem und laechelt deshalb so sicher.",
     "Sechste Begegnung, jetzt steht Hermann neben dem Landratsplakat und schaut "
     "dich an wie ein Spiegel. Er sagt: Zwei Chefs, ein Bus. Dann geht er, und "
     "das Plakat nickt fast mit. Der Landrat weiss von nichts. Oder er weiss von "
     "allem und laechelt deshalb so sicher.",
     "Sechste Begegnung, jetzt steht Hermann neben dem Landratsplakat und schaut "
     "dich an wie ein Spiegel. Er sagt: Zwei Chefs, ein Bus. Dann geht er, und "
     "das Plakat nickt fast mit. Der Landrat weiss von nichts. Oder er weiss von "
     "allem und laechelt deshalb so sicher.",
     3},
    {"bornemann_anhoerung", 6, 1,
     "Boss: Dr. Bornemann, Anhoerung", "Landrat Dr. Bornemann",
     "Dr. Bornemann fuehrt die Anhoerung ruhig und zaehlt deine Belege. Er bittet "
     "um Zahlen, Plaene und eine Erklaerung fuer die letzten Monate.",
     "Runde eins gegen Dr. Bornemann: die Anhoerung. Er sitzt hinter Akten, "
     "laechelt hinter Paragraphen und fragt nach Belegen, die du nicht hast, weil "
     "du sie nie hattest haben muessen. Jeder Satz von ihm klingt nach Outlet. "
     "Deine Antwort entscheidet, ob die zweite Runde ein Wahlkampf oder ein "
     "Begraebnis wird.",
     "Bornemann laechelt und zaehlt deine Scheissbelege laut vor: nichts, nichts "
     "und nochmal nichts. Er will dein Outlet, er will deine Zahlen, er will dich "
     "klein. Beiss zurueck.",
     3},
    {"bornemann_wahlkampf", 6, 1,
     "Boss: Dr. Bornemann, Wahlkampf", "Landrat Dr. Bornemann",
     "Runde zwei: Wahlkampf. Der Landrat braucht Stimmen, du brauchst Ruhe, und "
     "Hesepe braucht beides nicht gleichzeitig. Plakate, Reden, Versprechen an "
     "alle, die zuhoeren. Dein Ruf ueber achtzig bringt Spenden und Punkte, dein "
     "Ruf unter zwanzig bringt die Meute zurueck auf die Buehne.",
     "Runde zwei: Wahlkampf. Der Landrat braucht Stimmen, du brauchst Ruhe, und "
     "Hesepe braucht beides nicht gleichzeitig. Plakate, Reden, Versprechen an "
     "alle, die zuhoeren. Dein Ruf ueber achtzig bringt Spenden und Punkte, dein "
     "Ruf unter zwanzig bringt die Meute zurueck auf die Buehne.",
     "Runde zwei: Wahlkampf. Der Landrat braucht Stimmen, du brauchst Ruhe, und "
     "Hesepe braucht beides nicht gleichzeitig. Plakate, Reden, Versprechen an "
     "alle, die zuhoeren. Dein Ruf ueber achtzig bringt Spenden und Punkte, dein "
     "Ruf unter zwanzig bringt die Meute zurueck auf die Buehne.",
     3},
    {"bornemann_steuerpruefung", 6, 1,
     "Boss: Dr. Bornemann, Steuerpruefung", "Landrat Dr. Bornemann",
     "Runde drei: die Steuerpruefung. Der Landrat schickt seinen besten Rechner, "
     "und der rechnet, bis es wehtut. Aktenstau, Strafen, Kopfpauschalen: Alles "
     "steht auf dem Tisch, alles hat ein Vorzeichen. Wer hier sauber bleibt, "
     "bleibt Heimleiter. Wer hier faellt, wird zur Fussnote im Outlet-Prospekt.",
     "Runde drei: die Steuerpruefung. Der Landrat schickt seinen besten Rechner, "
     "und der rechnet, bis es wehtut. Aktenstau, Strafen, Kopfpauschalen: Alles "
     "steht auf dem Tisch, alles hat ein Vorzeichen. Wer hier sauber bleibt, "
     "bleibt Heimleiter. Wer hier faellt, wird zur Fussnote im Outlet-Prospekt.",
     "Runde drei: die Steuerpruefung. Der Landrat schickt seinen besten Rechner, "
     "und der rechnet, bis es wehtut. Aktenstau, Strafen, Kopfpauschalen: Alles "
     "steht auf dem Tisch, alles hat ein Vorzeichen. Wer hier sauber bleibt, "
     "bleibt Heimleiter. Wer hier faellt, wird zur Fussnote im Outlet-Prospekt.",
     3},
    {"amtsbonus_karte", 6, 2,
     "Amtsbonus oder Amtsfluch", "Erzaehler",
     "Jede neue Amtsperiode wuerfelt Bonus und Fluch: Wahljahr, Bestochenes "
     "Bauamt, Fax mit Standby. Du darfst die Karten ansehen, aber nicht neu "
     "wuerfeln. Der Kreis sagt: So ist das Amt. Der Stempel sagt: Dann stempel "
     "halt damit.",
     "Jede neue Amtsperiode wuerfelt Bonus und Fluch: Wahljahr, Bestochenes "
     "Bauamt, Fax mit Standby. Du darfst die Karten ansehen, aber nicht neu "
     "wuerfeln. Der Kreis sagt: So ist das Amt. Der Stempel sagt: Dann stempel "
     "halt damit.",
     "Jede neue Amtsperiode wuerfelt Bonus und Fluch: Wahljahr, Bestochenes "
     "Bauamt, Fax mit Standby. Du darfst die Karten ansehen, aber nicht neu "
     "wuerfeln. Der Kreis sagt: So ist das Amt. Der Stempel sagt: Dann stempel "
     "halt damit.",
     3},
    {"massenankunft", 7, 0,
     "Massenankunft", "Erzaehler",
     "Der Bus kommt voll an und alle wollen rein, die Betten sind voll und die "
     "Papiere warten. Massenankunft heisst: Dein Heim entscheidet jetzt, ob "
     "Hesepe ueberfordert oder zu gross zum Schliessen ist. Der Landkreis zahlt "
     "pro Kopf, die Nachbarschaft zaehlt Koepfe, und der Stempel muss schneller "
     "werden, als er kann.",
     "Der Bus kommt voll an und alle wollen rein, die Betten sind voll und die "
     "Papiere warten. Massenankunft heisst: Dein Heim entscheidet jetzt, ob "
     "Hesepe ueberfordert oder zu gross zum Schliessen ist. Der Landkreis zahlt "
     "pro Kopf, die Nachbarschaft zaehlt Koepfe, und der Stempel muss schneller "
     "werden, als er kann.",
     "Der Bus kommt voll an und alle wollen rein, die Betten sind voll und die "
     "Papiere warten. Massenankunft heisst: Dein Heim entscheidet jetzt, ob "
     "Hesepe ueberfordert oder zu gross zum Schliessen ist. Der Landkreis zahlt "
     "pro Kopf, die Nachbarschaft zaehlt Koepfe, und der Stempel muss schneller "
     "werden, als er kann.",
     3},
    {"abschiebe_bus", 7, 0,
     "Der Abschiebe-Bus", "Erzaehler",
     "Heute faehrt der Bus in die andere Richtung. Wer ohne Bescheid bleibt, "
     "geht, wer mit Bescheid bleibt, zaehlt doppelt, das ist die Buchhaltung des "
     "Kreises. Fast alle abgeschoben heisst leere Betten und weiterlaufende "
     "Verwaltungskosten. Der letzte Stempel dieses Tages gehoert keinem von euch. "
     "Er gehoert dem Bus.",
     "Heute faehrt der Bus in die andere Richtung. Wer ohne Bescheid bleibt, "
     "geht, wer mit Bescheid bleibt, zaehlt doppelt, das ist die Buchhaltung des "
     "Kreises. Fast alle abgeschoben heisst leere Betten und weiterlaufende "
     "Verwaltungskosten. Der letzte Stempel dieses Tages gehoert keinem von euch. "
     "Er gehoert dem Bus.",
     "Heute faehrt der Bus in die andere Richtung. Wer ohne Bescheid bleibt, "
     "geht, wer mit Bescheid bleibt, zaehlt doppelt, das ist die Buchhaltung des "
     "Kreises. Fast alle abgeschoben heisst leere Betten und weiterlaufende "
     "Verwaltungskosten. Der letzte Stempel dieses Tages gehoert keinem von euch. "
     "Er gehoert dem Bus.",
     3},
    {"kirchenasyl", 7, 2,
     "Kirchenasyl", "Erzaehler",
     "Die Gemeinde will Kirchenasyl, die Bewohner wollen Ruhe, der Landkreis will "
     "Puenktlichkeit. Kirchenasyl schuetzt fuer Tage und kostet Ruf bei allen, "
     "die Protokoll fuehren. Es schuetzt auch vor dem Bus, der nie beleidigt wird "
     "und nie wartet. Die Entscheidung steht im Flur und wartet auf deinen "
     "Stempel.",
     "Die Gemeinde will Kirchenasyl, die Bewohner wollen Ruhe, der Landkreis will "
     "Puenktlichkeit. Kirchenasyl schuetzt fuer Tage und kostet Ruf bei allen, "
     "die Protokoll fuehren. Es schuetzt auch vor dem Bus, der nie beleidigt wird "
     "und nie wartet. Die Entscheidung steht im Flur und wartet auf deinen "
     "Stempel.",
     "Die Gemeinde will Kirchenasyl, die Bewohner wollen Ruhe, der Landkreis will "
     "Puenktlichkeit. Kirchenasyl schuetzt fuer Tage und kostet Ruf bei allen, "
     "die Protokoll fuehren. Es schuetzt auch vor dem Bus, der nie beleidigt wird "
     "und nie wartet. Die Entscheidung steht im Flur und wartet auf deinen "
     "Stempel.",
     3},
    {"toiletten_notstand", 7, 2,
     "Toiletten-Notstand", "Frau Kessler",
     "Die Toiletten rufen den Notstand aus, der nur zaehlt, weil niemand ihn "
     "erklaeren muss. Frau Kessler meldet: Zu viele Bewohner, zu wenige Kabinen, "
     "ein Zustand zwischen Skandal und Geographie. Der Skill Toiletten-Notstand "
     "macht aus dem Elend eine Infrastruktur. Billig ist er nicht. Sauber wird er "
     "nie.",
     "Die Toiletten rufen den Notstand aus, der nur zaehlt, weil niemand ihn "
     "erklaeren muss. Frau Kessler meldet: Zu viele Bewohner, zu wenige Kabinen, "
     "ein Zustand zwischen Skandal und Geographie. Der Skill Toiletten-Notstand "
     "macht aus dem Elend eine Infrastruktur. Billig ist er nicht. Sauber wird er "
     "nie.",
     "Die Toiletten rufen den Notstand aus, der nur zaehlt, weil niemand ihn "
     "erklaeren muss. Frau Kessler meldet: Zu viele Bewohner, zu wenige Kabinen, "
     "ein Zustand zwischen Skandal und Geographie. Der Skill Toiletten-Notstand "
     "macht aus dem Elend eine Infrastruktur. Billig ist er nicht. Sauber wird er "
     "nie.",
     3},
    {"hermann_07", 7, 0,
     "Hermann und der letzte Bus", "Hermann",
     "Siebte und letzte Begegnung. Hermann steht am Bus, die Tuer offen, und sagt "
     "nur: Steig ein oder bleib. Er laechelt wie der Busfahrer, redet wie der "
     "Landrat und geht, bevor du antworten kannst. Wer alles gesehen hat, geht "
     "uebrigens nie ganz. Er wartet nur an der naechsten Haltestelle.",
     "Siebte und letzte Begegnung. Hermann steht am Bus, die Tuer offen, und sagt "
     "nur: Steig ein oder bleib. Er laechelt wie der Busfahrer, redet wie der "
     "Landrat und geht, bevor du antworten kannst. Wer alles gesehen hat, geht "
     "uebrigens nie ganz. Er wartet nur an der naechsten Haltestelle.",
     "Siebte und letzte Begegnung. Hermann steht am Bus, die Tuer offen, und sagt "
     "nur: Steig ein oder bleib. Er laechelt wie der Busfahrer, redet wie der "
     "Landrat und geht, bevor du antworten kannst. Wer alles gesehen hat, geht "
     "uebrigens nie ganz. Er wartet nur an der naechsten Haltestelle.",
     3},
    {"herr_k_geist", 7, 0,
     "Herr K.s Geist", "Herr K.",
     "Herr K. erscheint als Geist im Flur und spricht ruhig ueber den Keller und "
     "den Stempel. Er verschwindet, bevor du antworten kannst.",
     "Herr K. steht als Geist im Flur und schaut auf den Stempel, als waere er "
     "ein alter Kollege. Er sagt: Ich habe im Keller verloren, was du im Hof "
     "gewinnst. Dann verschwindet er in Richtung Roulette, wo er ohnehin "
     "hingehoert. Sein letzter Rat war eine Warnung. Sein vorletzter war ein "
     "Einsatz.",
     "Herr K. steht da wie ein nasser Sack und redet von Roulette und verlorenen "
     "Akten. Er war dein Vorgaenger, du bist sein Fehler. Der Stempel faellt "
     "spaeter von allein.",
     3},
    {"letzter_stempel", 7, 0,
     "Der letzte Stempel", "Erzaehler",
     "Der letzte Stempel faellt ruhig auf das Blatt. Die Steuerwoche ist "
     "gezaehlt, das Heim ist gezaehlt, der Rest ist Archiv.",
     "Die finale Steuerwoche zaehlt Ruf, Chaos, Leichen und Papiere und schreibt "
     "die Summe auf ein Blatt, das niemand mehr lesen will. Dann faellt der "
     "letzte Stempel. Er klingt wie alle davor und doch anders, weil danach kein "
     "neuer Bescheid kommt. Das Heim gehoert jetzt der Bilanz oder der "
     "Geschichte. Der Bus wartet bereits.",
     "Der letzte Stempel knallt aufs Papier, Scheisse, was fuer ein Laerm im "
     "Flur. Danach ist Ruhe, Akten zu, Bus da. Feierabend, du hast es geschafft "
     "oder vergessen.",
     3},
    {"finale_steuerwoche", 7, 1,
     "Boss: Finale Steuerwoche", "Frau Kessler",
     "Die finale Steuerwoche ist kein Gottesdienst mehr, sie ist ein Gericht mit "
     "Kaffeemaschine. Frau Kessler zaehlt, der Sachbearbeiter prueft, der Landrat "
     "wartet auf den Ausgang. Ruf ueber achtzig, Chaos unter neunzig, Leichen "
     "fast keine: Das ist der Weg zum Musterheim. Alles andere ist Geschichte mit "
     "Outlet.",
     "Die finale Steuerwoche ist kein Gottesdienst mehr, sie ist ein Gericht mit "
     "Kaffeemaschine. Frau Kessler zaehlt, der Sachbearbeiter prueft, der Landrat "
     "wartet auf den Ausgang. Ruf ueber achtzig, Chaos unter neunzig, Leichen "
     "fast keine: Das ist der Weg zum Musterheim. Alles andere ist Geschichte mit "
     "Outlet.",
     "Die finale Steuerwoche ist kein Gottesdienst mehr, sie ist ein Gericht mit "
     "Kaffeemaschine. Frau Kessler zaehlt, der Sachbearbeiter prueft, der Landrat "
     "wartet auf den Ausgang. Ruf ueber achtzig, Chaos unter neunzig, Leichen "
     "fast keine: Das ist der Weg zum Musterheim. Alles andere ist Geschichte mit "
     "Outlet.",
     3},
    {"karte_essensplan", 1, 2,
     "Essensplan der Woche", "Kuechenhilfe",
     "Die Kueche fragt, was es diese Woche gibt. Pansen-Pampe spart fuenfzig "
     "Prozent und kostet einen Rufpunkt je Steuerwoche. Schnitzel-Diplomatie "
     "kostet mehr und kauft Ruhe. Der Speiseplan ist klein, sein Ruf ist gross, "
     "und das Mittagessen entscheidet oefter ueber den Flur als jede Rede.",
     "Die Kueche fragt, was es diese Woche gibt. Pansen-Pampe spart fuenfzig "
     "Prozent und kostet einen Rufpunkt je Steuerwoche. Schnitzel-Diplomatie "
     "kostet mehr und kauft Ruhe. Der Speiseplan ist klein, sein Ruf ist gross, "
     "und das Mittagessen entscheidet oefter ueber den Flur als jede Rede.",
     "Die Kueche fragt, was es diese Woche gibt. Pansen-Pampe spart fuenfzig "
     "Prozent und kostet einen Rufpunkt je Steuerwoche. Schnitzel-Diplomatie "
     "kostet mehr und kauft Ruhe. Der Speiseplan ist klein, sein Ruf ist gross, "
     "und das Mittagessen entscheidet oefter ueber den Flur als jede Rede.",
     3},
    {"karte_wlan", 2, 2,
     "WLAN-Wunsch der Bewohner", "Erzaehler",
     "Die Bewohner wollen WLAN wie andere Parteien Wahlen. Ohne Netz kein Kontakt "
     "nach Hause, mit Netz kein Kontakt zum Hausflur. Ein Router kostet Geld und "
     "kauft Stunden Ruhe, die du sonst mit Rufen bezahlst. Der Wunsch steht an "
     "der Wand, in Filzstift, dreimal unterstrichen.",
     "Die Bewohner wollen WLAN wie andere Parteien Wahlen. Ohne Netz kein Kontakt "
     "nach Hause, mit Netz kein Kontakt zum Hausflur. Ein Router kostet Geld und "
     "kauft Stunden Ruhe, die du sonst mit Rufen bezahlst. Der Wunsch steht an "
     "der Wand, in Filzstift, dreimal unterstrichen.",
     "Die Bewohner wollen WLAN wie andere Parteien Wahlen. Ohne Netz kein Kontakt "
     "nach Hause, mit Netz kein Kontakt zum Hausflur. Ein Router kostet Geld und "
     "kauft Stunden Ruhe, die du sonst mit Rufen bezahlst. Der Wunsch steht an "
     "der Wand, in Filzstift, dreimal unterstrichen.",
     3},
    {"karte_spendenwelle", 2, 3,
     "Ruf ueber achtzig: Spenden", "Erzaehler",
     "Dein Ruf ist ueber achtzig gestiegen. Jetzt kommen Spenden, Einladungen und "
     "der Landkreis mit seinem Wahlkampfbonus. Wer beliebt ist, wird beschenkt, "
     "wer beschenkt wird, wird beobachtet. Frau Mueller schreibt diesmal einen "
     "Dankesbrief. Es gibt ihn. Du hast ihn gelesen. Zweimal.",
     "Dein Ruf ist ueber achtzig gestiegen. Jetzt kommen Spenden, Einladungen und "
     "der Landkreis mit seinem Wahlkampfbonus. Wer beliebt ist, wird beschenkt, "
     "wer beschenkt wird, wird beobachtet. Frau Mueller schreibt diesmal einen "
     "Dankesbrief. Es gibt ihn. Du hast ihn gelesen. Zweimal.",
     "Dein Ruf ist ueber achtzig gestiegen. Jetzt kommen Spenden, Einladungen und "
     "der Landkreis mit seinem Wahlkampfbonus. Wer beliebt ist, wird beschenkt, "
     "wer beschenkt wird, wird beobachtet. Frau Mueller schreibt diesmal einen "
     "Dankesbrief. Es gibt ihn. Du hast ihn gelesen. Zweimal.",
     3},
    {"karte_chaos_skandal", 4, 3,
     "Chaos ueber achtzig", "Erzaehler",
     "Chaos ueber achtzig heisst: Alle sechzig Sekunden ein Skandal, ein Brief, "
     "ein Anruf, ein Geruecht mit Unterschrift. Die Nachtschicht zaehlt die "
     "Ereignisse wie Rosenkranzperlen. Senke das Chaos, oder der Skandal wird zur "
     "Dienstplansparte. Bei hundert kommt das Gesundheitsamt. Das hat dann schon "
     "den Schluessel.",
     "Chaos ueber achtzig heisst: Alle sechzig Sekunden ein Skandal, ein Brief, "
     "ein Anruf, ein Geruecht mit Unterschrift. Die Nachtschicht zaehlt die "
     "Ereignisse wie Rosenkranzperlen. Senke das Chaos, oder der Skandal wird zur "
     "Dienstplansparte. Bei hundert kommt das Gesundheitsamt. Das hat dann schon "
     "den Schluessel.",
     "Chaos ueber achtzig heisst: Alle sechzig Sekunden ein Skandal, ein Brief, "
     "ein Anruf, ein Geruecht mit Unterschrift. Die Nachtschicht zaehlt die "
     "Ereignisse wie Rosenkranzperlen. Senke das Chaos, oder der Skandal wird zur "
     "Dienstplansparte. Bei hundert kommt das Gesundheitsamt. Das hat dann schon "
     "den Schluessel.",
     3},
    {"karte_dorffest", 2, 2,
     "Dorffest Hesepe", "Frau Mueller",
     "Das Dorffest bittet um Helfer, Kuchen und gute Nachbarschaft. Wer mitmacht, "
     "kauft Ruf um Preise, die kein Landkreis kennt. Wer fehlt, wird besprochen, "
     "und zwar in der Reihenfolge, in der man fehlt. Frau Mueller laechelt heute "
     "besonders schriftlich.",
     "Das Dorffest bittet um Helfer, Kuchen und gute Nachbarschaft. Wer mitmacht, "
     "kauft Ruf um Preise, die kein Landkreis kennt. Wer fehlt, wird besprochen, "
     "und zwar in der Reihenfolge, in der man fehlt. Frau Mueller laechelt heute "
     "besonders schriftlich.",
     "Das Dorffest bittet um Helfer, Kuchen und gute Nachbarschaft. Wer mitmacht, "
     "kauft Ruf um Preise, die kein Landkreis kennt. Wer fehlt, wird besprochen, "
     "und zwar in der Reihenfolge, in der man fehlt. Frau Mueller laechelt heute "
     "besonders schriftlich.",
     3},
};

static const StempelOptionData kStempelOptionen[STEMPEL_OPTIONEN_ANZAHL] = {
    {"erster_beschwerdebrief",
     "Hoeflich antworten und den Gehweg fegen lassen",
     -10, 2, 0, 0, 0, 0, 0, 0,
     "beschwerdebrief_beantwortet"},
    {"erster_beschwerdebrief",
     "Ignorieren und auf den naechsten Brief warten",
     0, -3, 2, 0, 0, 0, 0, 0,
     "beschwerdebrief_ignoriert"},
    {"erster_beschwerdebrief",
     "Persoenlich vorbeikommen und Kaffee anbieten",
     -5, 4, 1, 0, 0, 0, 0, 0,
     "mueller_kaffee"},
    {"erste_leichenabholung",
     "Bezahlen und nicht lange hinsehen",
     -10, 0, -2, -1, 0, 0, 0, 0,
     "erste_leichenabholung"},
    {"erste_leichenabholung",
     "Zuschlag fuer Diskretion zahlen",
     -25, 0, -5, 0, 0, 0, 0, 0,
     "leichen_diskret"},
    {"erste_leichenabholung",
     "Liege lassen und auf den Schamane warten",
     0, -2, 5, 0, 0, 0, 0, 0,
     "leiche_liegt"},
    {"kessler_steuerschreiben",
     "Steuerwoche manuell ausloesen und Fragen stellen",
     0, 0, 0, 0, 2, 0, 0, 0,
     "steuerwoche_gelernt"},
    {"kessler_steuerschreiben",
     "Nicken und weiterarbeiten",
     0, 0, 0, 0, 0, 0, 0, 0,
     "steuerwoche_gesehen"},
    {"kessler_steuerschreiben",
     "Um Aufschub bitten",
     0, 0, 3, 0, 0, 0, 0, 0,
     "aufschub_gebeten"},
    {"audit_drei_maengel",
     "Alle drei Maengel sofort beheben",
     -80, 3, 0, 0, 5, 0, 0, 0,
     "audit_bestanden"},
    {"audit_drei_maengel",
     "Nur den Aktenstau beheben und Rest vertagen",
     -30, 0, 2, 0, 3, 0, 0, 0,
     "audit_teilweise"},
    {"audit_drei_maengel",
     "Widerspruch einlegen und Zeit gewinnen",
     0, -3, 4, 0, 0, 0, 0, 0,
     "audit_widerspruch"},
    {"aktenstau_krise",
     "Sachbearbeiter fuer den Stau abstellen",
     0, 0, 0, 0, 4, 0, 0, 0,
     "stau_abgebaut"},
    {"aktenstau_krise",
     "Stempel-Salve auf alles druecken",
     0, 0, 3, 0, 2, 0, 0, 0,
     "stempel_salve"},
    {"aktenstau_krise",
     "Stau ignorieren und Strafe schlucken",
     -50, -3, 0, 0, 0, 0, 0, 0,
     "stau_geduldet"},
    {"buergerinitiative",
     "Tag der offenen Tuer anbieten",
     -40, 5, 0, 0, 0, 0, 0, 0,
     "offene_tuer"},
    {"buergerinitiative",
     "Ruhezeiten schriftlich zusichern",
     0, 2, -2, 0, 0, 0, 0, 0,
     "ruhezeiten_zugesagt"},
    {"buergerinitiative",
     "Aussitzen und auf Vergessen hoffen",
     0, -4, 3, 0, 0, 0, 0, 0,
     "initiative_ignoriert"},
    {"meute_warnung",
     "Sofort Rufarbeit leisten und Spenden sammeln",
     30, 6, 0, 0, 0, 0, 0, 0,
     "meute_abgewendet"},
    {"meute_warnung",
     "Wache und Security an den Zaun stellen",
     0, 0, -4, 0, 0, 0, 0, 0,
     "meute_zaun"},
    {"meute_warnung",
     "Nichts tun und auf besseres Wetter hoffen",
     0, -3, 8, 0, 0, 0, 0, 0,
     "meute_kommt"},
    {"waffen_willi_erstbesuch",
     "Erstkauf mit Heimleiter-Rabatt",
     -60, 0, 0, 0, 0, 0, 0, 3,
     "willi_erstkauf"},
    {"waffen_willi_erstbesuch",
     "Nur Preisliste lesen und gehen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "willi_kennengelernt"},
    {"waffen_willi_erstbesuch",
     "Sofort auf Vorrat kaufen",
     -180, 0, 2, 0, 0, 0, 0, 6,
     "willi_vorrat"},
    {"synagogen_timer",
     "Uhr ernst nehmen und Wache verdoppeln",
     -40, 0, -3, 0, 0, 0, 0, 0,
     "timer_beachtet"},
    {"synagogen_timer",
     "Uhr als Dekoration behandeln",
     0, 0, 2, 0, 0, 0, 0, 0,
     "timer_ignoriert"},
    {"synagogen_timer",
     "Nachbarschaftswache im Hof einladen",
     0, 3, -1, 0, 0, 0, 0, 0,
     "nachbarwache"},
    {"hermann_01",
     "Ihn ansprechen und nach seinem Namen fragen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_1"},
    {"hermann_01",
     "So tun, als waere alles normal",
     0, 0, 1, 0, 0, 0, 0, 0,
     "hermann_begegnung_1"},
    {"hermann_01",
     "Kevin losschicken, der Sache auf den Grund zu gehen",
     -25, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_1;kevin_spaeht"},
    {"hermann_02",
     "Ihn diesmal direkt ansprechen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_2"},
    {"hermann_02",
     "Kellerfenster zumachen und vergessen",
     0, 0, 2, 0, 0, 0, 0, 0,
     "hermann_begegnung_2"},
    {"hermann_02",
     "Den Muellwerker fragen, ob er ihn gesehen hat",
     -10, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_2"},
    {"bulli_251",
     "Bulli kaufen lassen und Umsatz verdoppeln",
     -150, 0, 0, 0, 0, 0, 0, 0,
     "bulli_tuning_251"},
    {"bulli_251",
     "Nur Motor pruefen lassen",
     -20, 0, 0, 0, 0, 0, 0, 0,
     "bulli_geprueft"},
    {"bulli_251",
     "Ablehnen und langsam weiterfahren",
     0, 0, 0, 0, 0, 0, 0, 0,
     "bulli_lang"},
    {"bankkredit",
     "Kredit nehmen und Betten kaufen",
     500, 0, 0, 0, 0, 4, 0, 0,
     "kredit_aufgenommen"},
    {"bankkredit",
     "Kredit nur als Reserve offen halten",
     100, 0, 0, 0, 0, 0, 0, 0,
     "kredit_reserve"},
    {"bankkredit",
     "Ablehnen und langsam wachsen",
     0, 0, -2, 0, 0, 0, 0, 0,
     "kredit_abgelehnt"},
    {"leichenwelle_gesundheitsamt",
     "Schamane rufen und Keller raeumen lassen",
     -150, 0, -4, -6, 0, 0, 0, 0,
     "schamane_gerufen"},
    {"leichenwelle_gesundheitsamt",
     "Muellabfuhr per Automatik losfahren",
     -60, 0, 0, -4, 0, 0, 0, 0,
     "muell_automatik"},
    {"leichenwelle_gesundheitsamt",
     "Alles liegen lassen und hoffen, dass es regnet",
     0, -6, 10, 0, 0, 0, 0, 0,
     "leichen_liegen"},
    {"hermann_03",
     "Warnung ernst nehmen und Checkpoint besetzen",
     -50, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_3;checkpoint_besetzt"},
    {"hermann_03",
     "Ihn der Wache melden",
     0, 0, 2, 0, 0, 0, 0, 0,
     "hermann_begegnung_3"},
    {"hermann_03",
     "Gar nicht erst hinschauen",
     0, 0, 4, 0, 0, 0, 0, 0,
     "hermann_begegnung_3"},
    {"staatsbuerger",
     "Bericht sauber und ehrlich schreiben",
     0, 2, 0, 0, 2, 0, 0, 0,
     "checkpoint_bericht_ehrlich"},
    {"staatsbuerger",
     "Bericht glaetten und Ruf schuetzen",
     0, 0, 3, 0, 1, 0, 0, 0,
     "checkpoint_bericht_geglaettet"},
    {"staatsbuerger",
     "Schweigen und Personal wechseln",
     -100, -5, 5, 0, 0, 0, 0, 0,
     "checkpoint_schweigen"},
    {"checkpoint_schuss",
     "Als Versehen protokollieren und zahlen",
     -120, -4, 0, 0, 0, 0, 0, 0,
     "checkpoint_versehen"},
    {"checkpoint_schuss",
     "Verfahren abwarten und Wache decken",
     0, 0, 3, 0, 0, 0, 0, 0,
     "checkpoint_verfahren"},
    {"checkpoint_schuss",
     "Kostenlos ehrlich sein und Ruf riskieren",
     0, -8, 0, 0, 3, 0, 0, 0,
     "checkpoint_ehrlich"},
    {"boss_meute",
     "Zaun halten und Wache bis zum Ende stehen lassen",
     0, 5, -6, 0, 0, 0, 0, 0,
     "boss_meute_geschlagen"},
    {"boss_meute",
     "Mit Willi verhandeln und Geld in die Runde werfen",
     -200, 0, -3, 0, 0, 0, 0, 0,
     "meute_gekauft"},
    {"boss_meute",
     "Aufgeben und die Nacht der Meute ueberlassen",
     0, -10, 15, 0, 0, 0, 0, 0,
     "meute_siegt"},
    {"hermann_04",
     "Die Frage stellen, wer er wirklich ist",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_4"},
    {"hermann_04",
     "Nicken und hoffen, dass er bald geht",
     0, 0, 1, 0, 0, 0, 0, 0,
     "hermann_begegnung_4"},
    {"hermann_04",
     "Dem Busfahrer hinterherfragen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_4;busfahrer_frage"},
    {"bierpreis_krise",
     "Bierpreis-Deckel einfuehren und Produktion sichern",
     80, 0, 4, 0, 0, 0, 0, 0,
     "bierpreis_deckel"},
    {"bierpreis_krise",
     "Preis schlucken und ruhig bleiben",
     -60, 0, -2, 0, 0, 0, 0, 0,
     "bier_teuer"},
    {"bierpreis_krise",
     "Hausbrau im Keller starten",
     -100, 0, 6, 0, 0, 0, 0, 0,
     "hausbrau"},
    {"betten_brandstiftung",
     "Brandschutz nachruesten und Saal kuehlen",
     -120, 3, -3, 0, 0, 0, 0, 0,
     "brandschutz_ok"},
    {"betten_brandstiftung",
     "Brandschutz egal und Aufraeumkosten druecken",
     -20, 0, 8, 0, 0, 0, 0, 0,
     "brandschutz_egal"},
    {"betten_brandstiftung",
     "Verursacher suchen und hart bestrafen",
     0, -4, 5, 0, 0, 0, 0, 0,
     "brandstaeter"},
    {"hermann_05",
     "Nach Herrn K. fragen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_5"},
    {"hermann_05",
     "Mitspielen und auf seinen Rat hoeren",
     -50, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_5"},
    {"hermann_05",
     "Ihn ziehen lassen und Keller absperren",
     0, 0, 2, 0, 0, 0, 0, 0,
     "hermann_begegnung_5"},
    {"roulette_drei_runden",
     "Alle drei Runden spielen und durchhalten",
     300, 0, -4, 0, 0, 0, 0, 0,
     "roulette_geschlagen"},
    {"roulette_drei_runden",
     "Nach Runde zwei aussteigen und Verlust begrenzen",
     -100, 0, 0, 0, 0, 0, 0, 0,
     "roulette_ausgestiegen"},
    {"roulette_drei_runden",
     "Tisch verlassen und Keller zumachen",
     0, -5, 6, 0, 0, 0, 0, 0,
     "roulette_abgebrochen"},
    {"schamane_kater",
     "Geisterschicht buchen und Keller raeumen",
     -200, 0, -5, -8, 0, 0, 0, 0,
     "geisterschicht"},
    {"schamane_kater",
     "Nur Beratung gegen Kopfweh uebernehmen",
     -30, 0, 0, 0, 0, 0, 0, 0,
     "schamane_kater"},
    {"schamane_kater",
     "Ablehnen und auf den Muellwerker setzen",
     0, 0, 3, 0, 0, 0, 0, 0,
     "schamane_abgelehnt"},
    {"sprengweste",
     "Notknopf kaufen und fuer den Ernstfall bereithalten",
     -250, 0, 0, 0, 0, 0, 0, 5,
     "sprengweste_gekauft"},
    {"sprengweste",
     "Knopf nur testen, ohne ihn zu scharf zu schalten",
     -40, 0, 2, 0, 0, 0, 0, 0,
     "sprengweste_getestet"},
    {"sprengweste",
     "Ablehnen und auf Wache und Zaun vertrauen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "sprengweste_abgelehnt"},
    {"hermann_06",
     "Nach dem Bus fragen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_6"},
    {"hermann_06",
     "Landrat beobachten und nichts sagen",
     0, 0, 2, 0, 0, 0, 0, 0,
     "hermann_begegnung_6"},
    {"hermann_06",
     "Frau Kessler die Szene melden",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_6"},
    {"bornemann_anhoerung",
     "Mit Zahlen und Steuerwochen antworten",
     0, 3, 0, 0, 3, 0, 0, 0,
     "anhoerung_bestanden"},
    {"bornemann_anhoerung",
     "Auf Zeit spielen und Nachweise versprechen",
     0, 0, 2, 0, 0, 0, 0, 0,
     "anhoerung_vertagt"},
    {"bornemann_anhoerung",
     "Konfrontieren und Outlet-Plaene angreifen",
     0, -3, 5, 0, 0, 0, 0, 0,
     "anhoerung_eskaliert"},
    {"bornemann_wahlkampf",
     "Wahlkampf mit eigenem Ruf mitbestreiten",
     150, 4, 0, 0, 0, 0, 0, 0,
     "wahlkampf_gespielt"},
    {"bornemann_wahlkampf",
     "Bornemann reden lassen und abwarten",
     0, 0, 2, 0, 0, 0, 0, 0,
     "wahlkampf_ausgesessen"},
    {"bornemann_wahlkampf",
     "Outlet verhindern und selbst Flagge zeigen",
     0, -2, 6, 0, 0, 0, 0, 0,
     "wahlkampf_eskaliert"},
    {"bornemann_steuerpruefung",
     "Sauber vorlegen und Pruefung bestehen",
     -50, 0, 0, 0, 4, 0, 0, 0,
     "steuerpruefung_bestanden"},
    {"bornemann_steuerpruefung",
     "Auf Kulanz und Gnade des Rechners hoffen",
     -150, 0, 3, 0, 0, 0, 0, 0,
     "steuerpruefung_kulanz"},
    {"bornemann_steuerpruefung",
     "Pruefung kippen und Verfahren riskieren",
     0, -6, 10, 0, 0, 0, 0, 0,
     "steuerpruefung_eskaliert"},
    {"amtsbonus_karte",
     "Bonuskarte annehmen und Periode starten",
     0, 0, 0, 0, 0, 0, 0, 0,
     "amtsbonus_angenommen"},
    {"amtsbonus_karte",
     "Fluchkarte umdrehen und trotzdem starten",
     0, 0, 3, 0, 0, 0, 0, 0,
     "amtsfluch_angenommen"},
    {"amtsbonus_karte",
     "Periode vertagen und Zahlen abwarten",
     -50, 0, 0, 0, 0, 0, 0, 0,
     "periode_vertagt"},
    {"massenankunft",
     "Alle aufnehmen und Betten sofort nachruesten",
     -200, 0, 5, 0, 0, 8, 0, 0,
     "massenankunft_aufgenommen"},
    {"massenankunft",
     "Nur mit gueltigem Bescheid einziehen lassen",
     0, 0, -2, 0, 3, 0, 0, 0,
     "massenankunft_gefiltert"},
    {"massenankunft",
     "Ueberforderung melden und Bus weiterleiten",
     0, -6, 2, 0, 0, 0, 0, 0,
     "massenankunft_abgelehnt"},
    {"abschiebe_bus",
     "Alle Abzuschiebenden sauber ausbuchten",
     0, -3, 0, 0, 4, 0, 0, 0,
     "abschiebung_sauber"},
    {"abschiebe_bus",
     "Verfahren verschleppen und Zeit kaufen",
     0, 0, 5, 0, 0, 0, 0, 0,
     "abschiebung_verzoegert"},
    {"abschiebe_bus",
     "Kirchenasyl anbieten und Konfrontation suchen",
     0, 5, 6, 0, 0, 0, 0, 0,
     "kirchenasyl_angebot"},
    {"kirchenasyl",
     "Kirchenasyl gewaehren und Gemeinde decken",
     0, 6, 4, 0, 0, 0, 0, 0,
     "kirchenasyl"},
    {"kirchenasyl",
     "Ablehnen und Landkreis-Regeln durchsetzen",
     0, -5, 0, 0, 2, 0, 0, 0,
     "kirchenasyl_abgelehnt"},
    {"kirchenasyl",
     "Verzoegern und auf alle Seiten Ruecksicht nehmen",
     0, 0, 3, 0, 0, 0, 0, 0,
     "kirchenasyl_vertagt"},
    {"toiletten_notstand",
     "Notstand-Upgrade kaufen und Kabinen verdoppeln",
     -300, 3, -6, 0, 0, 0, 0, 0,
     "toiletten_notstand"},
    {"toiletten_notstand",
     "Nur Schlange ordnen und Zeiten festlegen",
     0, 0, 2, 0, 0, 0, 0, 0,
     "toiletten_ordnung"},
    {"toiletten_notstand",
     "Ignorieren und auf Gewoehnung hoffen",
     0, -4, 8, 0, 0, 0, 0, 0,
     "toiletten_chaos"},
    {"hermann_07",
     "Ihn festhalten und die Wahrheit verlangen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_7"},
    {"hermann_07",
     "Einsteigen und mitfahren, wohin der Bus faehrt",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_7;bus_eingestiegen"},
    {"hermann_07",
     "Bleiben, stempeln und das Heim halten",
     0, 0, 0, 0, 0, 0, 0, 0,
     "hermann_begegnung_7;heim_gehalten"},
    {"herr_k_geist",
     "Mit dem Geist ueber den Keller reden",
     0, 0, -3, 0, 0, 0, 0, 0,
     "herr_k_geist"},
    {"herr_k_geist",
     "Geist ignorieren und weiterstempeln",
     0, 0, 3, 0, 0, 0, 0, 0,
     "herr_k_ignoriert"},
    {"herr_k_geist",
     "Schamane holen und Flur raeuchern lassen",
     -80, 0, -5, 0, 0, 0, 0, 0,
     "flur_geraeuchert"},
    {"letzter_stempel",
     "Stempel feierlich setzen und Bilanz ziehen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "letzter_stempel"},
    {"letzter_stempel",
     "Stempel kommentarlos setzen und nach Hause gehen",
     0, 0, -2, 0, 0, 0, 0, 0,
     "letzter_stempel"},
    {"letzter_stempel",
     "Noch eine Seite stempeln, weil es so schoen war",
     0, 0, 4, 0, 0, 0, 0, 0,
     "letzter_stempel"},
    {"finale_steuerwoche",
     "Sauber in die finale Woche gehen",
     0, 0, 0, 0, 0, 0, 0, 0,
     "finale_steuerwoche"},
    {"finale_steuerwoche",
     "Mit Stau und Chaos trotzdem durchziehen",
     0, -6, 8, 0, 0, 0, 0, 0,
     "finale_risiko"},
    {"finale_steuerwoche",
     "Woche verschieben und auf Rettung hoffen",
     -100, 0, 4, 0, 0, 0, 0, 0,
     "finale_vertagt"},
    {"karte_essensplan",
     "Pansen-Pampe servieren und sparen",
     40, -1, 0, 0, 0, 0, 0, 0,
     "pansen_pampe"},
    {"karte_essensplan",
     "Schnitzel-Diplomatie servieren",
     -60, 3, 0, 0, 0, 0, 0, 0,
     "schnitzel_diplomatie"},
    {"karte_essensplan",
     "Kaffee statt Deutschkurs ausgeben",
     -20, 0, -2, 0, 0, 0, 0, 0,
     "kaffee_statt_kurs"},
    {"karte_wlan",
     "Router kaufen und Ruhe einkaufen",
     -90, 0, -4, 0, 0, 0, 0, 0,
     "wlan"},
    {"karte_wlan",
     "Ablehnen und auf Hausregeln verweisen",
     0, -2, 3, 0, 0, 0, 0, 0,
     "wlan_abgelehnt"},
    {"karte_wlan",
     "Halbe Stunde taeglich an der Anmeldung erlauben",
     0, 0, -1, 0, 0, 0, 0, 0,
     "wlan_kompromiss"},
    {"karte_spendenwelle",
     "Spenden annehmen und sichtbar verbauen",
     150, 3, 0, 0, 0, 0, 0, 0,
     "spenden_welle"},
    {"karte_spendenwelle",
     "Spenden verteilen und Ruhe bewahren",
     50, 0, -3, 0, 0, 0, 0, 0,
     "spenden_verteilt"},
    {"karte_spendenwelle",
     "Spenden ablehnen, um unabhaengig zu bleiben",
     0, -2, 0, 0, 0, 0, 0, 0,
     "spenden_abgelehnt"},
    {"karte_chaos_skandal",
     "Chaos sofort senken und Wache verstaerken",
     -100, 0, -15, 0, 0, 0, 0, 0,
     "chaos_gesenkt"},
    {"karte_chaos_skandal",
     "Skandale aussitzen und Protokoll fuehren",
     0, 0, 5, 0, 0, 0, 0, 0,
     "skandal_protokoll"},
    {"karte_chaos_skandal",
     "Chaos als Marketing nutzen und Presse einladen",
     100, 0, 10, 0, 0, 0, 0, 0,
     "skandal_presse"},
    {"karte_dorffest",
     "Helfer und Kuchen schicken",
     -50, 6, 0, 0, 0, 0, 0, 0,
     "dorffest_helfer"},
    {"karte_dorffest",
     "Nur Kuchen schicken und zu Hause bleiben",
     -20, 2, 0, 0, 0, 0, 0, 0,
     "dorffest_kuchen"},
    {"karte_dorffest",
     "Fest auslassen und Hof sauber halten",
     0, -3, -2, 0, 0, 0, 0, 0,
     "dorffest_ausgelassen"},
};

#endif // PLAY469_STEMPEL_DATA_H

// stempel_story_data.js - erzeugt von gen_stempel.py aus stempel_story.json.
// Nicht von Hand aendern, Quelle ist die JSON.
export const STEMPEL_STORY = {
  "meta": {
    "schemaVersion": 1,
    "titel": "Asylheim – Der Stempel Gottes",
    "sprache": "de",
    "beschreibung": "Gemeinsame Story-Quelle für Web- und PS2-Fassung. Alle Spielertexte stehen hier; Web-JS und PS2-C++ werden daraus erzeugt."
  },
  "schimpfwortstufen": [
    {
      "id": "presse",
      "name": "Für die Presse",
      "level": 0,
      "priority": 0,
      "beschreibung": "Fast jugendfrei. Für Zeitungszitate, Anhörungen und alle, die so tun, als wäre Hesepe ein ganz normaler Ort.",
      "woerter": [
        "Mist",
        "Quatsch",
        "Ärgernis",
        "Unverschämtheit",
        "Zumwinkel",
        "Kaltschnäuzigkeit"
      ]
    },
    {
      "id": "asylheim",
      "name": "Asylheim",
      "level": 1,
      "priority": 1,
      "beschreibung": "Standardstufe des Hauses. Alles, was im Flur so gesagt wird, wenn der Bus schon weg ist.",
      "woerter": [
        "Scheiße",
        "Arschloch",
        "Wichser",
        "Hurensohn",
        "Bastard",
        "Dreckspack",
        "Spast",
        "Missgeburt"
      ]
    },
    {
      "id": "vollgas",
      "name": "Vollgas",
      "level": 2,
      "priority": 2,
      "beschreibung": "Zusätzlich zur Stufe Asylheim. Nur für Nachtschichten, Meuten und Tage, an denen der Stempel von allein fällt.",
      "woerter": [
        "Kanake",
        "Zigeuner",
        "Kartoffel",
        "Fotze",
        "Nutte",
        "Parasit",
        "Sozialschmarotzer",
        "Wirtschaftsflüchtling"
      ]
    }
  ],
  "sprachregeln": {
    "busfahrer": "Der Busfahrer wird nie beleidigt. Er ist immer schon weg, wenn jemand laut wird. Kein Text und keine Figur richtet ein Schimpfwort gegen ihn.",
    "richtungen": "Schimpfwörter kommen aus allen Richtungen: Bürgerinitiative, Bewohner, Security, Hermann, Landrat, Sachbearbeiter und Müllmann fluchen gleichermaßen.",
    "erzaehler": "Der Erzähler bleibt sachlich-fies und trocken. Er berichtet, er beleidigt nicht. Die Stufen steuern die Figurenrede, nicht die Erzählstimme.",
    "umschaltung": "Die Stufe ist jederzeit umschaltbar und bleibt im Spielstand gespeichert. Texte der aktiven Stufe haben Vorrang, sonst gilt der Basis-Text (Stufe Asylheim)."
  },
  "figuren": [
    {
      "id": "herr_k",
      "name": "Herr K.",
      "rolle": "Vorgänger als Heimleiter, seit Wochen verschwunden",
      "beschreibung": "Letzte Spur: der Roulette-Keller. Taucht später nur noch als Gerücht, als Schatten auf der Treppe und schließlich als Geist auf.",
      "sprachstil": "Früher: müde Amtssprache. Als Geist: erstaunlich gelassen, als hätte er den Keller nie verlassen.",
      "typischeStufe": 1
    },
    {
      "id": "landrat_bornemann",
      "name": "Landrat Dr. Bornemann",
      "rolle": "Landrat des Kreises, Auftraggeber und Druckquelle",
      "beschreibung": "Will aus Hesepe ein Outlet machen und das Heim zu groß zum Schließen. Lächelt, wenn er droht, und droht, wenn er lächelt.",
      "sprachstil": "Glattes Behördendeutsch mit Drohungen im Nebensatz. Beleidigt nie laut, immer mit Aktenzeichen.",
      "typischeStufe": 1
    },
    {
      "id": "frau_mueller",
      "name": "Frau Müller",
      "rolle": "Vorsitzende der Bürgerinitiative",
      "beschreibung": "Will Ruhe im Ort und führt Buch über jeden Verstoß: Lärm, Müll, zu viele Lichter nachts. Ihr Beschwerdebrief ist das erste Event.",
      "sprachstil": "Sachlich, penibel, unermüdlich. Schimpft nur in der zweiten Stufe und auch da wie ein Protokoll.",
      "typischeStufe": 0
    },
    {
      "id": "frau_kessler",
      "name": "Frau Kessler",
      "rolle": "Leiterin der Verwaltung, Hüterin der Steuerwoche",
      "beschreibung": "Hat das Formular erfunden, mit dem man Formulare beantragt. Ohne sie läuft keine Steuerwoche und kein Bescheid.",
      "sprachstil": "Kurz, trocken, ohne ein überflüssiges Wort. Flucht selten, aber wenn, dann sitzt es.",
      "typischeStufe": 1
    },
    {
      "id": "hermann",
      "name": "Hermann",
      "rolle": "Der Mann, der überall ist",
      "beschreibung": "Man sieht ihn am Zaun, am Kellerfenster, an der Bushaltestelle. Niemand weiß, ob er Landrat, Busfahrer oder beides war. Sieben Begegnungen führen zum geheimen Ending.",
      "sprachstil": "Sagt fast nichts. Ein Satz, dann ist er gegangen. Die anderen reden danach leiser.",
      "typischeStufe": 1
    },
    {
      "id": "waffen_willi",
      "name": "Waffen-Willi",
      "rolle": "Händler, Werkstatt und Gerücht im selben Zelt",
      "beschreibung": "Verkauft, was das Gesetz nicht kennt, und repariert, was nicht kaputt sein dürfte. Seine Preise steigen mit deinem Ruf.",
      "sprachstil": "Laut, jovial, geschäftig. Flucht wie ein Marktstand, rechnet wie ein Notar.",
      "typischeStufe": 2
    },
    {
      "id": "schamane",
      "name": "Schamane",
      "rolle": "Geisterschicht für Leichen und Keller",
      "beschreibung": "Arbeitslose Geister werden bei ihm Zeilenweise abgebaut. Manchmal hat er einen Kater, manchmal Besuch von drüben.",
      "sprachstil": "Ruhig, bildhaft, leicht verkatert. Behandelt Tote wie Überstunden.",
      "typischeStufe": 1
    },
    {
      "id": "praktikant_kevin",
      "name": "Praktikant Kevin",
      "rolle": "Billigste Arbeitskraft des Hauses (25 €)",
      "beschreibung": "Kann alles zum ersten Mal und nichts zum zweiten Mal richtig. Für 25 Euro allerdings: ein Geschenk an jeden Haushalt.",
      "sprachstil": "Eifrig, planlos, erstaunlich unerschütterlich. Lernt durch Schaden.",
      "typischeStufe": 1
    },
    {
      "id": "sachbearbeiter",
      "name": "Sachbearbeiter",
      "rolle": "Prüfer des Kreises, Herr über Aktenstau und Audit",
      "beschreibung": "Kommt zur Steuerwoche mit Stift, Waage und Ermahnungen. Zählt Mängel, nicht Menschen. Sein Audit entscheidet über Akte 1.",
      "sprachstil": "Paragraphen-Deutsch, höflich und gnadenlos. Beschwerdebriefe formuliert er als Dienstaufsichtsbeschwerde gegen sich selbst.",
      "typischeStufe": 1
    },
    {
      "id": "muellmann",
      "name": "Müllmann",
      "rolle": "Müllabfuhr, Parkplatz und letzte Fahrt",
      "beschreibung": "Fährt für 10 Euro, was sonst keiner fährt. Brummt, lädt, ist weg. Sparabo-Kunden bekommen ihn manchmal betrunken.",
      "sprachstil": "Knapp, derb, ehrlich. Sagt, was Sache ist, und ist dann schon wieder im Auto.",
      "typischeStufe": 2
    },
    {
      "id": "busfahrer",
      "name": "Busfahrer",
      "rolle": "Fährt an, wartet, fährt ab",
      "beschreibung": "Der einzige Mensch in Hesepe, den niemand beleidigt. Er ist immer schon weg, bevor es laut werden kann.",
      "sprachstil": "Sagt nur: Tür zu, Abfahrt, nächste Haltestelle. Mehr muss niemand wissen.",
      "typischeStufe": 0
    },
    {
      "id": "erzaehler",
      "name": "Erzähler",
      "rolle": "Sachlich-fiese Erzählstimme",
      "beschreibung": "Berichtet aus der Dienststube des Schicksals. Kein Mitleid, kein Lob, nur Feststellungen mit Aktenzeichen.",
      "sprachstil": "Trocken, kurz, ohne ein Schimpfwort. Die Figuren fluchen selbst, er protokolliert.",
      "typischeStufe": 1
    }
  ],
  "balance": {
    "startwerte": {
      "geld": 200,
      "betten": 4,
      "bewohner": 0,
      "ruf": 50,
      "chaos": 10,
      "leichen": 0
    },
    "kopfpauschaleEuroProSekunde": 0.25,
    "steuerwoche": {
      "sekunden": 180,
      "euroJeBewohner": 25,
      "sekundenManuell": true,
      "aktenstauSchwelle": 0.2,
      "aktenstauStrafeProzent": 0.1,
      "aktenstauRufMalus": -3
    },
    "personal": [
      {
        "id": "praktikant_kevin",
        "name": "Praktikant Kevin",
        "startpreis": 25,
        "maxStufe": 10
      },
      {
        "id": "kuechenhilfe",
        "name": "Küchenhilfe",
        "startpreis": 80,
        "maxStufe": 10
      },
      {
        "id": "putzkraft",
        "name": "Putzkraft",
        "startpreis": 120,
        "maxStufe": 10
      },
      {
        "id": "sicherheitskraft",
        "name": "Sicherheitskraft",
        "startpreis": 180,
        "maxStufe": 10
      },
      {
        "id": "sachbearbeiter",
        "name": "Sachbearbeiter",
        "startpreis": 220,
        "maxStufe": 10
      },
      {
        "id": "muellwerker",
        "name": "Müllwerker",
        "startpreis": 500,
        "maxStufe": 10
      },
      {
        "id": "schamane",
        "name": "Schamane",
        "startpreis": 2500,
        "maxStufe": 10
      },
      {
        "id": "amtssimulator_2000",
        "name": "Amtssimulator 2000",
        "startpreis": 50000,
        "maxStufe": 10
      }
    ],
    "personalKostenFormel": {
      "beschreibung": "Kosten der nächsten Stufe je Rolle: Startpreis mal 1,16 hoch Stufe.",
      "faktor": 1.16,
      "maxStufe": 10
    },
    "betten": {
      "startpreis": 80,
      "wachstumsfaktor": 1.28,
      "beschreibung": "Preis des nächsten Bettes: 80 mal 1,28 hoch Bettenanzahl."
    },
    "skills": {
      "baeume": [
        {
          "name": "Bürokratie",
          "skills": [
            "Stempel-Salve",
            "Kettenduldung",
            "Aktenvernichter",
            "Fax aus der Hölle",
            "Beamtenstatus"
          ]
        },
        {
          "name": "Küche & Hygiene",
          "skills": [
            "Pansen-Pampe",
            "Schnitzel-Diplomatie",
            "Duschvorhang",
            "Toiletten-Notstand",
            "Kaffee statt Deutschkurs"
          ]
        },
        {
          "name": "Sicherheit & Gewalt",
          "skills": [
            "Stock & Knoblauch",
            "Klappe zu Affe tot",
            "Rasiermesser-Ritual",
            "Waffen-Willi-Rabatt",
            "Sprengwesten-Notknopf"
          ]
        },
        {
          "name": "Rausch & Aberglaube",
          "skills": [
            "Bierpreis-Deckel",
            "Kippenpause",
            "Roulette-Abend",
            "Schamanen-Schicht",
            "Geister-Kantine"
          ]
        }
      ]
    },
    "upgrades": [
      {
        "id": "muellabfuhr_sparabo",
        "name": "Müllabfuhr-Sparabo",
        "effekt": "Abholung 10 auf 5 Euro verbilligt.",
        "nebenwirkung": "Die Müllabfuhr kommt manchmal betrunken. Ladung und Uhrzeit werden zum Glücksspiel."
      },
      {
        "id": "billigschnitzel_pansen_pampe",
        "name": "Billigschnitzel „Pansen-Pampe“",
        "effekt": "Küchenkosten minus 50 Prozent.",
        "nebenwirkung": "Ruf minus 1 je Steuerwoche. Die Bewohner merken den Unterschied vor der Prüfung."
      },
      {
        "id": "bulli_tuning_251",
        "name": "Bulli-Tuning 251 km/h",
        "effekt": "Lieferumsatz plus 100 Prozent.",
        "nebenwirkung": "Unfallchance plus 10 Prozent. Der Bulli fährt jetzt schneller, als der TÜV lesen kann."
      },
      {
        "id": "sprengwesten_notknopf",
        "name": "Sprengwesten-Notknopf",
        "effekt": "Opfert einen Bewohner und richtet großen Schaden bei der Meute an.",
        "nebenwirkung": "Ruf minus 10, Chaos plus 10. Die Bilanz lügt danach in beide Richtungen."
      },
      {
        "id": "bierpreis_deckel",
        "name": "Bierpreis-Deckel",
        "effekt": "Produktion plus 15 Prozent, weil alle ruhiger sind.",
        "nebenwirkung": "Mehr Rausch, mehr Prügeleien. Die Nachtschicht dankt es nicht."
      },
      {
        "id": "brandschutz_egal",
        "name": "Brandschutz? Egal",
        "effekt": "Aufräumkosten stark gesenkt.",
        "nebenwirkung": "Brandstiftung wird wahrscheinlicher. Der Keller kennt jetzt Abkürzungen."
      }
    ],
    "schwellen": [
      {
        "id": "ruf_meute",
        "bedingung": "ruf < 20",
        "effekt": "Die Meute rückt an."
      },
      {
        "id": "ruf_spenden",
        "bedingung": "ruf > 80",
        "effekt": "Spenden und Wahlkampfbonus."
      },
      {
        "id": "chaos_skandal",
        "bedingung": "chaos >= 80",
        "effekt": "Alle 60 Sekunden ein Skandal-Event."
      },
      {
        "id": "chaos_razzia",
        "bedingung": "chaos == 100",
        "effekt": "Gesundheitsamt-Razzia."
      },
      {
        "id": "leichen_schamane",
        "bedingung": "leichen > 5",
        "effekt": "Der Schamane wird gebraucht."
      },
      {
        "id": "leichen_gesundheitsamt",
        "bedingung": "leichen > 10",
        "effekt": "Das Gesundheitsamt kommt vorbei."
      },
      {
        "id": "aktenstau_strafe",
        "bedingung": "aktenstauAnteil > 0,20",
        "effekt": "10 Prozent Strafe und Ruf minus 3 je Steuerwoche."
      }
    ],
    "prestige": {
      "name": "Amtsperiode beenden",
      "freischaltung": {
        "akteAb": 6,
        "gesamtumsatzAb": 1000000
      },
      "reset": [
        "geld",
        "bewohner",
        "betten",
        "personalstufen",
        "upgrades",
        "ruf",
        "chaos",
        "leichen"
      ],
      "bleibt": [
        "storyFlags",
        "skills",
        "beamtenpunkte",
        "codex",
        "schimpfwortstufe",
        "endings"
      ],
      "beamtenpunkteFormel": "floor(sqrt(gesamtumsatz / 10000)) + Story-Boni",
      "einnahmenJePunktProzent": 4,
      "startbettAlleXPunkte": 5,
      "beispieleAmtsbonus": [
        "Wahljahr: Ruf sinkt schneller",
        "Bauamt bestochen: Betten 20 Prozent billiger"
      ],
      "ngPlusName": "Endlos-Amt"
    },
    "offline": {
      "maxStunden": 8,
      "ertragAnteil": 0.5,
      "upgradeName": "Faxgerät mit Standby",
      "upgradeMaxStunden": 24,
      "upgradeErtragAnteil": 1.0
    },
    "keinGameOver": true,
    "gameOverHinweis": "Es gibt kein endgültiges Game Over. Höchstens Checkpoint-Rücksprung oder Zwangspause, bis der Landkreis wieder Geld schickt."
  },
  "akte": [
    {
      "id": 0,
      "titel": "Willkommen in Hesepe",
      "beschreibung": "Vier Wochen Probezeit, vier Betten, ein Stempel. Der Vorgänger ist weg, die Müllabfuhr kommt schon für 10 Euro, und der erste Beschwerdebrief liegt bereit.",
      "eroeffnungstext": "Du bist der neue Heimleiter von Hesepe. Vier Wochen Probezeit, vier Betten, null Bewohner, zweihundert Euro. Dein Vorgänger Herr K. ist verschwunden, seine letzte Spur führt in den Roulette-Keller. Der Landkreis zahlt pro Kopf, die Müllabfuhr kommt schon für zehn Euro, und der Stempel auf deinem Schreibtisch wartet auf Arbeit. Willkommen in Hesepe. Der Bus ist schon wieder weg.",
      "ziele": [
        "Ersten Bescheid stempeln und ein Bett aufstellen",
        "Ersten Bewohner einziehen lassen und Kopfpauschale kassieren",
        "Erste Leiche per Müllabfuhr entsorgen lassen",
        "Ersten Beschwerdebrief der Bürgerinitiative beantworten"
      ],
      "freischaltbedingungen": {
        "typ": "start"
      },
      "schritte": [
        {
          "id": "stempel",
          "titel": "Der Stempel",
          "text": "Jeder Bescheid braucht deinen Stempel. Ein Druck, ein Geräusch, ein Mensch ist jetzt dein Problem. Das ist der ganze Beruf, der Rest ist Warten auf die Steuerwoche."
        },
        {
          "id": "bett",
          "titel": "Das Bett",
          "text": "Ohne freies Bett kein Bewohner, ohne Bewohner kein Geld. Das erste Bett kostet 80 Euro, das nächste mehr. So ist das mit allem, was zählt."
        },
        {
          "id": "tageskreis",
          "titel": "Der Tageskreis",
          "text": "Tag und Nacht wechseln sich ab, wie es sich gehört. Nachts wird es ruhig, morgens wird es teuer. Die Uhr im Hof entscheidet, wann der Stempel ruht."
        },
        {
          "id": "erste_leichenabholung",
          "titel": "Die erste Leiche",
          "text": "Irgendwann liegt jemand auf dem Flur, der nicht mehr aufsteht. Die Müllabfuhr kommt für zehn Euro und fragt nicht. Das ist in Hesepe kein Service, das ist Tradition."
        },
        {
          "id": "erster_beschwerdebrief",
          "titel": "Der erste Beschwerdebrief",
          "text": "Frau Müller von der Bürgerinitiative schreibt gegen alles, was nachts Licht macht. Beantworte ihn schnell, höflich und ohne ihn komplett zu erfüllen. Das ist Diplomatie auf Hesesich."
        }
      ]
    },
    {
      "id": 1,
      "titel": "Papier frisst Menschen",
      "beschreibung": "Frau Kessler führt die Steuerwoche, der Aktenstau wächst, und der Sachbearbeiter zählt Mängel. Wer Papier frisst, muss auch welches liefern.",
      "eroeffnungstext": "Frau Kessler hat das Büro übernommen, bevor du angekommen bist. Sie führt die Steuerwoche wie einen Gottesdienst und straft jeden Aktenstau, der über zwanzig Prozent steigt. Der Sachbearbeiter des Kreises kommt zum Audit und zählt deine Mängel wie Jahre im Knast. Drei Stück genügen für Ärger. Nummer eins hat schon unterschrieben.",
      "ziele": [
        "Erste Steuerwoche bestehen, ohne in den Aktenstau zu rutschen",
        "Erste Skills aus einem der vier Bäume freischalten",
        "Audit mit höchstens drei Mängeln hinter dich bringen",
        "Sachbearbeiter als Personal einstellen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 0
      },
      "schritte": [
        {
          "id": "frau_kessler",
          "titel": "Frau Kessler",
          "text": "Frau Kessler kennt jeden Paragraphen auswendig und jeden Bewohner nach Aktenzeichen. Wenn sie dich in die Verwaltung einlädt, bring einen Stempel und gute Ausreden mit."
        },
        {
          "id": "steuerwoche",
          "titel": "Die Steuerwoche",
          "text": "Alle drei Minuten zählt der Landkreis deine Bewohner und zahlt 25 Euro pro Kopf. Saubere Papiere geben Bonus, Aktenstau kostet zehn Prozent und drei Rufpunkte. Die Steuerwoche ist dein Gehalt, deine Prüfung und dein Urteil in einem."
        },
        {
          "id": "aktenstau",
          "titel": "Der Aktenstau",
          "text": "Über zwanzig Prozent Stau heißt zehn Prozent Strafe und Rufverlust. Ein Sachbearbeiter räumt ihn weg, bevor er zur Dienstaufsichtsbeschwerde wird. Das ist kein Rat, das ist Buchhaltung."
        },
        {
          "id": "sachbearbeiter",
          "titel": "Der Sachbearbeiter",
          "text": "Er kommt mit Stift, Waage und Ermahnungen. Er zählt Mängel, keine Menschen, und seine Fehlerquote ist niedriger als deine. Kauf ihn dir, bevor er dich kauft."
        },
        {
          "id": "erste_skills",
          "titel": "Die ersten Skills",
          "text": "Vier Bäume, je fünf Äste: Bürokratie, Küche und Hygiene, Sicherheit und Gewalt, Rausch und Aberglaube. Der erste Skill ist billig und ändert alles. So fängt Abhängigkeit an."
        },
        {
          "id": "audit_drei_maengel",
          "titel": "Das Audit mit drei Mängeln",
          "text": "Der Sachbearbeiter sucht drei Mängel: ein Stau, ein Ruf unter fünfzig, eine Leiche zu lange auf dem Flur. Findet er alle drei, musst du nachbessern, bevor die nächste Steuerwoche kommt."
        }
      ]
    },
    {
      "id": 2,
      "titel": "Integration ist ein dehnbarer Begriff",
      "beschreibung": "Deutschkurs, Dorffest und Bürgerinitiative. Dein Ruf entscheidet, ob die Nachbarschaft klatscht oder die Meute anrückt.",
      "eroeffnungstext": "In Hesepe heißt Integration: alle sind dagegen, solange es laut ist. Frau Müller führt Buch, das Dorffest braucht Helfer, und dein Ruf entscheidet, ob Spenden kommen oder die Meute. Waffen-Willi parkt hinter der Halle und wartet auf Kundschaft. Der Synagogen-Timer am Zaun erinnert dich freundlich daran, dass manche Uhren nicht rückwärts laufen. Hermann steht am Fenster. Er stand da schon gestern.",
      "ziele": [
        "Ruf über 80 bringen und die erste Spendenwelle auslösen",
        "Ruf niemals unter 20 fallen lassen, sonst kommt die Meute",
        "Waffen-Willi als Händler freischalten",
        "Erste Hermann-Begegnung überleben und nicht darüber sprechen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 1,
        "rufMin": 30
      },
      "schritte": []
    },
    {
      "id": 3,
      "titel": "Bulli, Bullen, Bullshit",
      "beschreibung": "Fahrten mit 251 km/h, Leichen im Keller, der Müllwerker als Automatik und ein Bankkredit, den man bereuen kann.",
      "eroeffnungstext": "Der Bulli ist getunt, der TÜV ist bestochen und die Banken schreiben dir Briefe, die nach Geld riechen. Leichen stapeln sich nur, wenn man nicht hinsieht, also sieh hin: Der Müllwerker fährt jetzt automatisch. Die Wache hält die Meute auf Abstand, bis sie es nicht mehr tut. Und der Kredit will zurück, mit Zinsen, in dieser Reihenfolge.",
      "ziele": [
        "Bulli-Tuning 251 km/h kaufen und die Unfallchance überleben",
        "Müllwerker als Automatik einstellen",
        "Bankkredit aufnehmen und bis zur Steuerwoche zurückzahlen",
        "Erste Leichenwelle ohne Gesundheitsamt überstehen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 2
      },
      "schritte": []
    },
    {
      "id": 4,
      "titel": "Nacht der Wache",
      "beschreibung": "Nachtwache, ein Schuss am Checkpoint und Hermanns Gebiss. Der Gewaltpegel steigt, wenn du nicht schläfst.",
      "eroeffnungstext": "Nachts gehört das Heim denen, die wach bleiben. Irgendwo am Checkpoint fällt ein Schuss und jemand ruft Staatsbürger, als wäre das ein Passwort. Hermann zeigt sein Gebiss und meint es ernst. Deine Waffen machen alles schneller und nichts besser. Die Meute kommt nachts in Wellen, und der Boss wartet schon am Zaun.",
      "ziele": [
        "Nachtwache einrichten und Gewaltpegel unter Kontrolle halten",
        "Checkpoint-Schuss klären, ohne den Ruf zu ruinieren",
        "Meute-Nachtwelle überstehen",
        "Boss Meute am Zaun schlagen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 3,
        "bettenMin": 12
      },
      "schritte": []
    },
    {
      "id": 5,
      "titel": "Rausch & Auferstehung",
      "beschreibung": "Bierpreis-Krise, Brandstiftung im Bettensaal und Roulette im Keller. Der Schamane hat einen Kater und die Geister Schichtdienst.",
      "eroeffnungstext": "Der Bierpreis steigt, die Betten brennen und im Keller dreht sich das Roulette wie ein schlecht gewarteter Ventilator. Der Schamane hat einen Kater und trotzdem mehr Toten als du Bewohner. Herr K. lässt von sich hören, was man von ihm hören kann. Wer hier auferstehen will, braucht drei Runden Glück und einen starken Magen.",
      "ziele": [
        "Bierpreis-Krise mit Deckel oder mit Geduld überstehen",
        "Brandstiftung im Bettensaal stoppen oder billig aufräumen",
        "Roulette-Den im Keller freischalten",
        "Boss Roulette in drei Runden schlagen und Schamane mit Kater abholen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 4,
        "leichenMin": 1
      },
      "schritte": []
    },
    {
      "id": 6,
      "titel": "Die Amtsperiode",
      "beschreibung": "Landrat Dr. Bornemann will ein Outlet, du willst bleiben. Prestige, Beamtenpunkte und ein Wahlkampf, der nicht deiner ist.",
      "eroeffnungstext": "Landrat Dr. Bornemann lächelt und zeigt dir das Outlet auf dem Lageplan. Zu groß zum Schließen, sagt er, und meint: zu groß zum Aufgeben für ihn. Ab jetzt zählt die Amtsperiode: Prestige, Beamtenpunkte, ein Amtsbonus oder ein Fluch, gewürfelt wie ein Los. Der Landrat wartet mit Anhörung, Wahlkampf und Steuerprüfung. Drei Akten, ein Gegner, null Freundlichkeit.",
      "ziele": [
        "Prestige über Akte 6 oder eine Million Gesamtumsatz freischalten",
        "Erste Amtsperiode mit Beamtenpunkten beenden",
        "Amtsbonus und Amtsfluch der neuen Periode festlegen",
        "Boss Dr. Bornemann in Anhörung, Wahlkampf und Steuerprüfung schlagen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 5,
        "gesamtumsatzMin": 250000
      },
      "schritte": []
    },
    {
      "id": 7,
      "titel": "Too big to fail",
      "beschreibung": "Massenankunft, Abschiebe-Bus, Kirchenasyl und ein Toiletten-Notstand für die Ewigkeit. Am Ende zählt nur noch der letzte Stempel.",
      "eroeffnungstext": "Der Bus kommt voll an und fährt leer ab, oder umgekehrt, das entscheidet jetzt du. Die Gemeinde will Kirchenasyl, die Toiletten rufen nach dem Notstand und Herr K. steht als Geist im Flur und wartet auf seinen Satz. Die finale Steuerwoche zählt alles: Ruf, Chaos, Leichen, Papiere. Danach fällt der letzte Stempel und das Heim gehört der Geschichte oder der Bilanz.",
      "ziele": [
        "Massenankunft und Abschiebe-Bus ohne Kollaps bewältigen",
        "Kirchenasyl-Entscheidung treffen und Ruf davontragen",
        "Herrn K.s Geist und den letzten Stempel erleben",
        "Finale Steuerwoche bestehen und ein Ending auslösen"
      ],
      "freischaltbedingungen": {
        "typ": "akteAbgeschlossen",
        "akt": 6
      },
      "schritte": []
    }
  ],
  "endings": [
    {
      "id": "musterheim_hesepe",
      "titel": "Musterheim Hesepe",
      "geheim": false,
      "bedingungen": {
        "rufMin": 80,
        "leichenMax": 1,
        "papiereSauber": true
      },
      "text": "Der Landkreis hängt dir eine Plakette an die Tür: Musterheim Hesepe. Frau Müller schreibt einen freundlichen Brief. Es gibt ihn. Der Stempel ruht zufrieden auf dem dritten Blatt, und selbst die Müllabfuhr fährt diesmal langsam vorbei, aus Respekt."
    },
    {
      "id": "asylcare_se",
      "titel": "AsylCare SE",
      "geheim": false,
      "bedingungen": {
        "gesamtumsatzMin": 1000000,
        "rufMax": 40,
        "gewinnMax": true
      },
      "text": "Die Holding kauft dich, deine Liste und deine Leichen im selben Paket. Aus dem Heim wird AsylCare SE, aus dir wird ein Posten in der Bilanz. Der Ruf ist unter vierzig, der Gewinn ist es nicht. Der Stempel bekommt ein Firmenlogo und darf weiterstempeln, jetzt mit Unterschrift."
    },
    {
      "id": "endstation_hesepe",
      "titel": "Endstation Hesepe",
      "geheim": false,
      "bedingungen": {
        "chaosMin": 90,
        "oderLeichenMin": 10
      },
      "text": "Das Heim brennt und wird als Erlebnis-Outlet neu eröffnet. Führungen laufen durch den Bettensaal, der Rauchgeruch gehört zum Konzept. Chaos über neunzig oder zehn Leichen: Irgendwas davon war unvermeidlich. Der letzte Stempel verkohlt mit Stil."
    },
    {
      "id": "der_leere_bus",
      "titel": "Der leere Bus",
      "geheim": false,
      "bedingungen": {
        "fastAlleAbgeschoben": true,
        "verwaltungskostenLaeuftWeiter": true
      },
      "text": "Fast alle sind abgeschoben, der Bus fährt leer durch Hesepe und die Verwaltungskosten laufen weiter, Monat für Monat. Ein Heim ohne Bewohner, ein Stempel ohne Papier, ein Budget ohne Ende. Der Busfahrer nickt dir zu. Er hat schon wieder Feierabend."
    },
    {
      "id": "hermann",
      "titel": "Hermann",
      "geheim": true,
      "bedingungen": {
        "hermannBegegnungen": 7
      },
      "text": "Sieben Begegnungen und jedes Mal stand er schon da. Landrat oder Busfahrer oder beides: Hermann war der Mann, der alles gesehen hat, bevor es passiert ist. Am Ende steigt er in den Bus, schließt die Tür und der Stempel fällt von allein. Das Heim bleibt. Er geht. Oder umgekehrt."
    }
  ],
  "events": [
    {
      "id": "erster_beschwerdebrief",
      "akt": 0,
      "art": "story",
      "titel": "Der erste Beschwerdebrief",
      "sprecher": "Frau Müller",
      "text": "Sehr geehrte Heimleitung, schreibt Frau Müller von der Bürgerinitiative. Nachts brennt Licht, morgens ist der Gehweg dreckig, und der Bus hält zu lange. Sie zählt alles auf, Punkt für Punkt, als wäre das Heim eine einzige Baustelle mit Unterschrift. Es ist der erste von vielen Briefen. Er wird nicht besser.",
      "texteNachStufe": {
        "0": "Frau Müller bittet höflich um Ruhe, Lichtreduktion und einen sauberen Gehweg. Sie zählt ihre Punkte ruhig auf und bittet um Antwort innerhalb einer Woche.",
        "2": "Frau Müller schreibt, das sei ja wohl die reinste Scheißbude, Licht die ganze Nacht, Dreck auf dem Gehweg, und wer zum Teufel halte da an. Punkt für Punkt steht es da, und ganz unten: Dreckspack antwortet gefälligst."
      },
      "optionen": [
        {
          "text": "Höflich antworten und den Gehweg fegen lassen",
          "effekte": {
            "geld": -10,
            "ruf": 2,
            "flags": [
              "beschwerdebrief_beantwortet"
            ]
          }
        },
        {
          "text": "Ignorieren und auf den nächsten Brief warten",
          "effekte": {
            "ruf": -3,
            "chaos": 2,
            "flags": [
              "beschwerdebrief_ignoriert"
            ]
          }
        },
        {
          "text": "Persönlich vorbeikommen und Kaffee anbieten",
          "effekte": {
            "geld": -5,
            "ruf": 4,
            "chaos": 1,
            "flags": [
              "mueller_kaffee"
            ]
          }
        }
      ]
    },
    {
      "id": "erste_leichenabholung",
      "akt": 0,
      "art": "story",
      "titel": "Abholung für zehn Euro",
      "sprecher": "Müllmann",
      "text": "Jemand liegt auf dem Flur und steht nicht auf. Die Müllabfuhr kommt für zehn Euro, der Müllmann lädt ohne Fragen und ohne Blick. Das Protokoll sagt: Abholung erledigt. Der Stempel sagt: Fall geschlossen. In Hesepe ist das kein Skandal, das ist Logistik.",
      "optionen": [
        {
          "text": "Bezahlen und nicht lange hinsehen",
          "effekte": {
            "geld": -10,
            "leichen": -1,
            "chaos": -2,
            "flags": [
              "erste_leichenabholung"
            ]
          }
        },
        {
          "text": "Zuschlag für Diskretion zahlen",
          "effekte": {
            "geld": -25,
            "chaos": -5,
            "flags": [
              "leichen_diskret"
            ]
          }
        },
        {
          "text": "Liege lassen und auf den Schamane warten",
          "effekte": {
            "chaos": 5,
            "ruf": -2,
            "flags": [
              "leiche_liegt"
            ]
          }
        }
      ]
    },
    {
      "id": "kessler_steuerschreiben",
      "akt": 1,
      "art": "story",
      "titel": "Frau Kessler ruft zur Steuerwoche",
      "sprecher": "Frau Kessler",
      "text": "Frau Kessler erklärt die Steuerwoche in elf Sätzen, von denen jeder ein eigenes Formular verdient. Alle drei Minuten zählt der Kreis deine Bewohner, zahlt 25 Euro pro Kopf und prüft die Papiere. Sauber gibt Bonus, Stau gibt Strafe. Am Ende sagt sie: Der Rest ist Ihre Akte. Sie bleibt an der Tür stehen, bis du nickst.",
      "optionen": [
        {
          "text": "Steuerwoche manuell auslösen und Fragen stellen",
          "effekte": {
            "papiere": 2,
            "flags": [
              "steuerwoche_gelernt"
            ]
          }
        },
        {
          "text": "Nicken und weiterarbeiten",
          "effekte": {
            "flags": [
              "steuerwoche_gesehen"
            ]
          }
        },
        {
          "text": "Um Aufschub bitten",
          "effekte": {
            "chaos": 3,
            "flags": [
              "aufschub_gebeten"
            ]
          }
        }
      ]
    },
    {
      "id": "audit_drei_maengel",
      "akt": 1,
      "art": "boss",
      "titel": "Audit mit drei Mängeln",
      "sprecher": "Sachbearbeiter",
      "text": "Der Sachbearbeiter des Kreises steht im Flur und zählt. Mangel eins: Aktenstau über zwanzig Prozent. Mangel zwei: Ruf unter fünfzig. Mangel drei: eine Leiche zu lange auf dem Weg. Er schreibt sie auf, ohne mit der Wimper zu zucken. Drei Mängel heißt Nachbesserung vor der nächsten Steuerwoche, sonst wird aus dem Audit ein Verfahren.",
      "texteNachStufe": {
        "0": "Der Sachbearbeiter zählt die Mängel ruhig auf und bittet um Nachbesserung bis zur nächsten Steuerwoche. Er bleibt freundlich und unerbittlich zugleich.",
        "2": "Der Sachbearbeiter zählt deine Scheißarbeit laut vor: Stau bis zur Decke, Ruf im Keller, Leiche auf dem Flur. Drei Mängel, Arschloch. Unterschreib und mach die Bude sauber, sonst macht es der Kreis für dich, teurer."
      },
      "optionen": [
        {
          "text": "Alle drei Mängel sofort beheben",
          "effekte": {
            "geld": -80,
            "papiere": 5,
            "ruf": 3,
            "flags": [
              "audit_bestanden"
            ]
          }
        },
        {
          "text": "Nur den Aktenstau beheben und Rest vertagen",
          "effekte": {
            "geld": -30,
            "papiere": 3,
            "chaos": 2,
            "flags": [
              "audit_teilweise"
            ]
          }
        },
        {
          "text": "Widerspruch einlegen und Zeit gewinnen",
          "effekte": {
            "chaos": 4,
            "ruf": -3,
            "flags": [
              "audit_widerspruch"
            ]
          }
        }
      ]
    },
    {
      "id": "aktenstau_krise",
      "akt": 1,
      "art": "schwelle",
      "titel": "Der Stau wächst",
      "sprecher": "Sachbearbeiter",
      "text": "Über zwanzig Prozent deiner Akten warten auf einen Stempel, der nicht kommt. Die nächste Steuerwoche kürzt zehn Prozent und drei Rufpunkte. Der Stapel auf dem Schreibtisch wächst Kippstufe um Kippstufe. Frau Kessler sagt nichts. Das ist ihr lautester Satz.",
      "optionen": [
        {
          "text": "Sachbearbeiter für den Stau abstellen",
          "effekte": {
            "papiere": 4,
            "flags": [
              "stau_abgebaut"
            ]
          }
        },
        {
          "text": "Stempel-Salve auf alles drücken",
          "effekte": {
            "papiere": 2,
            "chaos": 3,
            "flags": [
              "stempel_salve"
            ]
          }
        },
        {
          "text": "Stau ignorieren und Strafe schlucken",
          "effekte": {
            "geld": -50,
            "ruf": -3,
            "flags": [
              "stau_geduldet"
            ]
          }
        }
      ]
    },
    {
      "id": "buergerinitiative",
      "akt": 2,
      "art": "story",
      "titel": "Die Bürgerinitiative tagt",
      "sprecher": "Frau Müller",
      "text": "Die Bürgerinitiative Hesepe tagt im Gemeindehaus und hat nur ein Thema: dein Heim. Frau Müller führt das Protokoll, zählt Lärm, Licht und Fremde und verspricht, jeden Verstoß an den Landkreis zu melden. Sie ist nicht dein Feind. Sie ist etwas Schlimmeres: geduldig, organisiert und ungefähr zwanzig Leute stark.",
      "optionen": [
        {
          "text": "Tag der offenen Tür anbieten",
          "effekte": {
            "geld": -40,
            "ruf": 5,
            "flags": [
              "offene_tuer"
            ]
          }
        },
        {
          "text": "Ruhezeiten schriftlich zusichern",
          "effekte": {
            "ruf": 2,
            "chaos": -2,
            "flags": [
              "ruhezeiten_zugesagt"
            ]
          }
        },
        {
          "text": "Aussitzen und auf Vergessen hoffen",
          "effekte": {
            "ruf": -4,
            "chaos": 3,
            "flags": [
              "initiative_ignoriert"
            ]
          }
        }
      ]
    },
    {
      "id": "meute_warnung",
      "akt": 2,
      "art": "schwelle",
      "titel": "Ruf unter zwanzig",
      "sprecher": "Erzähler",
      "text": "Dein Ruf ist unter zwanzig gefallen. Am Ortsrand versammeln sich die ersten Gesichter vom Stammtisch, die Fackeln sind noch aus, aber die Stimmung ist an. In Hesepe nennt man das die Meute. Sie kommt, wenn der Anstand geht, und sie geht erst wieder, wenn es ihr zu langweilig oder zu teuer wird.",
      "texteNachStufe": {
        "0": "Dein Ruf ist gesunken. Am Ortsrand versammeln sich Leute, die Unruhe versprechen. Halte den Ruf über zwanzig oder rechne mit Ärger.",
        "2": "Ruf unter zwanzig, du Dreckspack. Am Zaun stehen sie schon, die Meute, und sie haben Bock. Bring den Ruf hoch oder schick Willi los, du Arschloch."
      },
      "optionen": [
        {
          "text": "Sofort Rufarbeit leisten und Spenden sammeln",
          "effekte": {
            "geld": 30,
            "ruf": 6,
            "flags": [
              "meute_abgewendet"
            ]
          }
        },
        {
          "text": "Wache und Security an den Zaun stellen",
          "effekte": {
            "chaos": -4,
            "flags": [
              "meute_zaun"
            ]
          }
        },
        {
          "text": "Nichts tun und auf besseres Wetter hoffen",
          "effekte": {
            "chaos": 8,
            "ruf": -3,
            "flags": [
              "meute_kommt"
            ]
          }
        }
      ]
    },
    {
      "id": "waffen_willi_erstbesuch",
      "akt": 2,
      "art": "story",
      "titel": "Waffen-Willi parkt hinter der Halle",
      "sprecher": "Waffen-Willi",
      "text": "Hinter der Halle steht ein Zelt, davor Waffen-Willi mit einem Lächeln wie ein Preisschild. Er verkauft, was der Landkreis nicht kennt, und repariert, was keiner reparieren dürfte. Dein Ruf entscheidet seinen Preis. Er sagt: Für Freunde immer. Dann schaut er auf deine Akte.",
      "optionen": [
        {
          "text": "Erstkauf mit Heimleiter-Rabatt",
          "effekte": {
            "geld": -60,
            "gewaltpegel": 3,
            "flags": [
              "willi_erstkauf"
            ]
          }
        },
        {
          "text": "Nur Preisliste lesen und gehen",
          "effekte": {
            "flags": [
              "willi_kennengelernt"
            ]
          }
        },
        {
          "text": "Sofort auf Vorrat kaufen",
          "effekte": {
            "geld": -180,
            "gewaltpegel": 6,
            "chaos": 2,
            "flags": [
              "willi_vorrat"
            ]
          }
        }
      ]
    },
    {
      "id": "synagogen_timer",
      "akt": 2,
      "art": "story",
      "titel": "Der Synagogen-Timer",
      "sprecher": "Erzähler",
      "text": "Am Zaun hängt eine Uhr, die keiner aufgehängt haben will. Sie zählt runter, wenn am Ort Ärger droht, und sie zählt für alle gleich. Manche Nachbarn stellen sich danach den Wecker, manche die Taschenlampe. Du stempelst weiter. Die Uhr stört sich nicht daran, und das ist das Beunruhigendste an ihr.",
      "optionen": [
        {
          "text": "Uhr ernst nehmen und Wache verdoppeln",
          "effekte": {
            "geld": -40,
            "chaos": -3,
            "flags": [
              "timer_beachtet"
            ]
          }
        },
        {
          "text": "Uhr als Dekoration behandeln",
          "effekte": {
            "chaos": 2,
            "flags": [
              "timer_ignoriert"
            ]
          }
        },
        {
          "text": "Nachbarschaftswache im Hof einladen",
          "effekte": {
            "ruf": 3,
            "chaos": -1,
            "flags": [
              "nachbarwache"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_01",
      "akt": 2,
      "art": "story",
      "titel": "Hermann am Fenster",
      "sprecher": "Hermann",
      "text": "Hermann steht am Fenster deiner Dienststube und schaut rein, als wäre er der Hausherr. Er sagt einen Satz: Der Bus kommt gleich. Dann ist er weg. Der Bus kommt auch gleich, das stimmt sogar. Nur warum er das wusste, weißt du erst beim siebten Mal.",
      "optionen": [
        {
          "text": "Ihn ansprechen und nach seinem Namen fragen",
          "effekte": {
            "flags": [
              "hermann_begegnung_1"
            ]
          }
        },
        {
          "text": "So tun, als wäre alles normal",
          "effekte": {
            "chaos": 1,
            "flags": [
              "hermann_begegnung_1"
            ]
          }
        },
        {
          "text": "Kevin losschicken, der Sache auf den Grund zu gehen",
          "effekte": {
            "geld": -25,
            "flags": [
              "hermann_begegnung_1",
              "kevin_spaeht"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_02",
      "akt": 3,
      "art": "story",
      "titel": "Hermann am Kellerfenster",
      "sprecher": "Hermann",
      "text": "Zum zweiten Mal steht Hermann am Kellerfenster und schaut auf die Leichenliste, die du nie aufgehängt hast. Er nickt, als hätte er sie gelesen, und sagt: Noch drei. Dann ist er weg. Du hast nichts gesagt. Der Keller war leer und trotzdem voll, was genau das Problem war.",
      "optionen": [
        {
          "text": "Ihn diesmal direkt ansprechen",
          "effekte": {
            "flags": [
              "hermann_begegnung_2"
            ]
          }
        },
        {
          "text": "Kellerfenster zumachen und vergessen",
          "effekte": {
            "chaos": 2,
            "flags": [
              "hermann_begegnung_2"
            ]
          }
        },
        {
          "text": "Den Müllwerker fragen, ob er ihn gesehen hat",
          "effekte": {
            "geld": -10,
            "flags": [
              "hermann_begegnung_2"
            ]
          }
        }
      ]
    },
    {
      "id": "bulli_251",
      "akt": 3,
      "art": "karte",
      "titel": "Bulli-Tuning auf 251",
      "sprecher": "Waffen-Willi",
      "text": "Waffen-Willi bietet dir Tuning auf 251 km/h an. Der Bulli liefert doppelt, fährt aber auch doppelt so oft gegen irgendwas. Seine Werkstatt riecht nach Benzin und Versprechen. Er sagt: Schnell ist sicher, wenn alle anderen langsam sind. Das stimmt zur Hälfte.",
      "optionen": [
        {
          "text": "Bulli kaufen lassen und Umsatz verdoppeln",
          "effekte": {
            "geld": -150,
            "flags": [
              "bulli_tuning_251"
            ]
          }
        },
        {
          "text": "Nur Motor prüfen lassen",
          "effekte": {
            "geld": -20,
            "flags": [
              "bulli_geprueft"
            ]
          }
        },
        {
          "text": "Ablehnen und langsam weiterfahren",
          "effekte": {
            "flags": [
              "bulli_lang"
            ]
          }
        }
      ]
    },
    {
      "id": "bankkredit",
      "akt": 3,
      "art": "karte",
      "titel": "Der Kredit der Kreisbank",
      "sprecher": "Erzähler",
      "text": "Die Kreisbank bietet dir einen Kredit, groß genug für Betten und Personal und klein genug für Zinsen. Der Berater lächelt wie ein Mann, der Provisionen zählt. Zurückzahlen musst du bis zur übernächsten Steuerwoche. Das Formular hat elf Seiten. Vier davon sind Zinseszins.",
      "optionen": [
        {
          "text": "Kredit nehmen und Betten kaufen",
          "effekte": {
            "geld": 500,
            "betten": 4,
            "flags": [
              "kredit_aufgenommen"
            ]
          }
        },
        {
          "text": "Kredit nur als Reserve offen halten",
          "effekte": {
            "geld": 100,
            "flags": [
              "kredit_reserve"
            ]
          }
        },
        {
          "text": "Ablehnen und langsam wachsen",
          "effekte": {
            "chaos": -2,
            "flags": [
              "kredit_abgelehnt"
            ]
          }
        }
      ]
    },
    {
      "id": "leichenwelle_gesundheitsamt",
      "akt": 3,
      "art": "schwelle",
      "titel": "Leichen über zehn zählen",
      "sprecher": "Erzähler",
      "text": "Über zehn Leichen und das Gesundheitsamt meldet sich an. Es will zählen, riechen und protokollieren, in dieser Reihenfolge. Der Schamane wäre jetzt über zwanzig Euro Personal wert, inklusive Geisterschicht. Der Müllwerker kann Automatik, aber er kann keine Akten fälschen. Noch nicht.",
      "optionen": [
        {
          "text": "Schamane rufen und Keller räumen lassen",
          "effekte": {
            "geld": -150,
            "leichen": -6,
            "chaos": -4,
            "flags": [
              "schamane_gerufen"
            ]
          }
        },
        {
          "text": "Müllabfuhr per Automatik losfahren",
          "effekte": {
            "geld": -60,
            "leichen": -4,
            "flags": [
              "muell_automatik"
            ]
          }
        },
        {
          "text": "Alles liegen lassen und hoffen, dass es regnet",
          "effekte": {
            "chaos": 10,
            "ruf": -6,
            "flags": [
              "leichen_liegen"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_03",
      "akt": 4,
      "art": "story",
      "titel": "Hermann zeigt sein Gebiss",
      "sprecher": "Hermann",
      "text": "Dritte Begegnung, Nachtwache, und Hermann lächelt mit einem Gebiss, das in keine Akte passt. Er sagt: Pass auf den Checkpoint auf. Dann geht er, ohne den Kopf zu drehen, und die Wache schwört, er wäre nie da gewesen. Am Checkpoint fällt später genau ein Schuss. Das Protokoll schweigt.",
      "optionen": [
        {
          "text": "Warnung ernst nehmen und Checkpoint besetzen",
          "effekte": {
            "geld": -50,
            "flags": [
              "hermann_begegnung_3",
              "checkpoint_besetzt"
            ]
          }
        },
        {
          "text": "Ihn der Wache melden",
          "effekte": {
            "chaos": 2,
            "flags": [
              "hermann_begegnung_3"
            ]
          }
        },
        {
          "text": "Gar nicht erst hinschauen",
          "effekte": {
            "chaos": 4,
            "flags": [
              "hermann_begegnung_3"
            ]
          }
        }
      ]
    },
    {
      "id": "staatsbuerger",
      "akt": 4,
      "art": "story",
      "titel": "Staatsbürger!",
      "sprecher": "Erzähler",
      "text": "Es ist Nacht am Checkpoint und jemand schreit Staatsbürger, als wäre das ein Zauberwort. Die Wache hält inne, der Schuss fällt trotzdem, und danach ist alles Protokoll. Wer geschossen hat, weiß nur der, der es war. Wer es war, steht jetzt im Bericht. Die Nacht hat gelernt, dass Worte hier nichts abfangen.",
      "texteNachStufe": {
        "0": "Am Checkpoint fällt ein Ruf und ein Schuss. Die Wache ermittelt ruhig weiter und schreibt alles in den Bericht.",
        "2": "Staatsbürger, schreit einer, und dann knallt es trotzdem. Scheißnacht. Was danach kommt, gehört der Wache, dem Bericht und dem Anwalt, den du noch nicht hast."
      },
      "optionen": [
        {
          "text": "Bericht sauber und ehrlich schreiben",
          "effekte": {
            "ruf": 2,
            "papiere": 2,
            "flags": [
              "checkpoint_bericht_ehrlich"
            ]
          }
        },
        {
          "text": "Bericht glätten und Ruf schützen",
          "effekte": {
            "papiere": 1,
            "chaos": 3,
            "flags": [
              "checkpoint_bericht_geglaettet"
            ]
          }
        },
        {
          "text": "Schweigen und Personal wechseln",
          "effekte": {
            "geld": -100,
            "chaos": 5,
            "ruf": -5,
            "flags": [
              "checkpoint_schweigen"
            ]
          }
        }
      ]
    },
    {
      "id": "checkpoint_schuss",
      "akt": 4,
      "art": "story",
      "titel": "Der Checkpoint-Schuss",
      "sprecher": "Sachbearbeiter",
      "text": "Der Schuss vom Checkpoint landet in deiner Akte. Der Sachbearbeiter will wissen: billig oder teuer, Bewohner oder Staatsbürger, Absicht oder Versehen. Schüsse auf Bewohner sind billig, hat er gesagt, mit exakt der Stimme, mit der man Preise vorliest. Die Antwort entscheidet über Ruf, Geld und Schlaf.",
      "optionen": [
        {
          "text": "Als Versehen protokollieren und zahlen",
          "effekte": {
            "geld": -120,
            "ruf": -4,
            "flags": [
              "checkpoint_versehen"
            ]
          }
        },
        {
          "text": "Verfahren abwarten und Wache decken",
          "effekte": {
            "chaos": 3,
            "flags": [
              "checkpoint_verfahren"
            ]
          }
        },
        {
          "text": "Kostenlos ehrlich sein und Ruf riskieren",
          "effekte": {
            "ruf": -8,
            "papiere": 3,
            "flags": [
              "checkpoint_ehrlich"
            ]
          }
        }
      ]
    },
    {
      "id": "boss_meute",
      "akt": 4,
      "art": "boss",
      "titel": "Boss: Die Meute",
      "sprecher": "Erzähler",
      "text": "Die Meute steht am Zaun und ist gekommen, um zu bleiben. Fackeln, Stimmen, Steine im Ärmel. Deine Wache zählt weniger Leute als die andere Seite, aber du hast den Zaun, den Bulli und Willi im Rücken. Wenn du diese Nacht überstehst, gehört dir der Hof. Wenn nicht, gehört er denen, die ihn anzünden.",
      "texteNachStufe": {
        "0": "Die Meute versammelt sich am Zaun. Deine Wache stellt sich ruhig daneben und bittet um Abstand und Ruhe.",
        "2": "Die Meute steht da und grölt. Scheiße, ist das laut. Deine Leute am Zaun sind weniger, aber sie haben Stöcke und Willi hat was hinterm Rücken. Jetzt wird es ernst, du Arschloch."
      },
      "optionen": [
        {
          "text": "Zaun halten und Wache bis zum Ende stehen lassen",
          "effekte": {
            "chaos": -6,
            "ruf": 5,
            "flags": [
              "boss_meute_geschlagen"
            ]
          }
        },
        {
          "text": "Mit Willi verhandeln und Geld in die Runde werfen",
          "effekte": {
            "geld": -200,
            "chaos": -3,
            "flags": [
              "meute_gekauft"
            ]
          }
        },
        {
          "text": "Aufgeben und die Nacht der Meute überlassen",
          "effekte": {
            "chaos": 15,
            "ruf": -10,
            "flags": [
              "meute_siegt"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_04",
      "akt": 4,
      "art": "story",
      "titel": "Hermann nach der Welle",
      "sprecher": "Hermann",
      "text": "Vierte Begegnung, direkt nach der Meute-Nacht. Hermann steht im Hof, als hätte er die ganze Schlacht von der Bank aus beobachtet. Er sagt: Gut gehalten. Dann nickt er dem Busfahrer zu, den sonst niemand sieht. Zum ersten Mal fragst du dich, warum er den Busfahrer kennt.",
      "optionen": [
        {
          "text": "Die Frage stellen, wer er wirklich ist",
          "effekte": {
            "flags": [
              "hermann_begegnung_4"
            ]
          }
        },
        {
          "text": "Nicken und hoffen, dass er bald geht",
          "effekte": {
            "chaos": 1,
            "flags": [
              "hermann_begegnung_4"
            ]
          }
        },
        {
          "text": "Dem Busfahrer hinterherfragen",
          "effekte": {
            "flags": [
              "hermann_begegnung_4",
              "busfahrer_frage"
            ]
          }
        }
      ]
    },
    {
      "id": "bierpreis_krise",
      "akt": 5,
      "art": "karte",
      "titel": "Die Bierpreis-Krise",
      "sprecher": "Erzähler",
      "text": "Bier wird teurer, Stimmung wird kürzer. Ohne Deckel kippt die Produktion, mit Deckel kippen die Nachtschichten. Der Bierpreis-Deckel gibt fünfzehn Prozent Produktion und nimmt dir dafür Ruhe, Schlaf und zwei Zähne aus dem Zahnputzbecher der Nachtwache.",
      "optionen": [
        {
          "text": "Bierpreis-Deckel einführen und Produktion sichern",
          "effekte": {
            "geld": 80,
            "chaos": 4,
            "flags": [
              "bierpreis_deckel"
            ]
          }
        },
        {
          "text": "Preis schlucken und ruhig bleiben",
          "effekte": {
            "geld": -60,
            "chaos": -2,
            "flags": [
              "bier_teuer"
            ]
          }
        },
        {
          "text": "Hausbrau im Keller starten",
          "effekte": {
            "geld": -100,
            "chaos": 6,
            "flags": [
              "hausbrau"
            ]
          }
        }
      ]
    },
    {
      "id": "betten_brandstiftung",
      "akt": 5,
      "art": "karte",
      "titel": "Brandstiftung im Bettensaal",
      "sprecher": "Erzähler",
      "text": "Ein Bett brennt, der Saal riecht nach Kerzenwachs und schlechtem Gewissen. Brandschutz? Egal wäre jetzt billig im Aufräumen und teuer am Ruf. Die Bewohner wollen WLAN, Licht und Abstand zum Feuer. In dieser Reihenfolge, heute Abend.",
      "optionen": [
        {
          "text": "Brandschutz nachrüsten und Saal kühlen",
          "effekte": {
            "geld": -120,
            "ruf": 3,
            "chaos": -3,
            "flags": [
              "brandschutz_ok"
            ]
          }
        },
        {
          "text": "Brandschutz egal und Aufräumkosten drücken",
          "effekte": {
            "geld": -20,
            "chaos": 8,
            "flags": [
              "brandschutz_egal"
            ]
          }
        },
        {
          "text": "Verursacher suchen und hart bestrafen",
          "effekte": {
            "chaos": 5,
            "ruf": -4,
            "flags": [
              "brandstaeter"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_05",
      "akt": 5,
      "art": "story",
      "titel": "Hermann im Roulette-Keller",
      "sprecher": "Hermann",
      "text": "Fünfte Begegnung, unten im Keller, wo das Roulette läuft und Herr K. zuletzt gesehen wurde. Hermann sitzt am Tisch, als wäre die Kugel für ihn gefallen. Er sagt: Drei Runden. Dann geht er, und die Kugel bleibt liegen, wo sie ist. Kevin schwört, er hätte nie einen Mann gesehen, der so sitzt.",
      "optionen": [
        {
          "text": "Nach Herrn K. fragen",
          "effekte": {
            "flags": [
              "hermann_begegnung_5"
            ]
          }
        },
        {
          "text": "Mitspielen und auf seinen Rat hören",
          "effekte": {
            "geld": -50,
            "flags": [
              "hermann_begegnung_5"
            ]
          }
        },
        {
          "text": "Ihn ziehen lassen und Keller absperren",
          "effekte": {
            "chaos": 2,
            "flags": [
              "hermann_begegnung_5"
            ]
          }
        }
      ]
    },
    {
      "id": "roulette_drei_runden",
      "akt": 5,
      "art": "boss",
      "titel": "Boss: Roulette in drei Runden",
      "sprecher": "Erzähler",
      "text": "Der Roulette-Boss im Keller kennt keine Gnade und keine Pausen. Drei Runden entscheiden über Geld, Ruf und wer den Keller morgens wieder verlässt. Die Kugel läuft rund, die Blicke der Bewohner auch. Wer hier verliert, zahlt doppelt: einmal im Einsatz, einmal im Ruf.",
      "texteNachStufe": {
        "0": "Drei Runden Roulette entscheiden über Einsatz und Ruf. Die Kugel läuft ruhig und unerbittlich weiter.",
        "2": "Drei Runden, du Wichser, und dann ist Schluss mit lustig. Die Kugel dreht sich, die Bude bebt, und wer verliert, zahlt den ganzen Saal."
      },
      "optionen": [
        {
          "text": "Alle drei Runden spielen und durchhalten",
          "effekte": {
            "geld": 300,
            "chaos": -4,
            "flags": [
              "roulette_geschlagen"
            ]
          }
        },
        {
          "text": "Nach Runde zwei aussteigen und Verlust begrenzen",
          "effekte": {
            "geld": -100,
            "flags": [
              "roulette_ausgestiegen"
            ]
          }
        },
        {
          "text": "Tisch verlassen und Keller zumachen",
          "effekte": {
            "chaos": 6,
            "ruf": -5,
            "flags": [
              "roulette_abgebrochen"
            ]
          }
        }
      ]
    },
    {
      "id": "schamane_kater",
      "akt": 5,
      "art": "story",
      "titel": "Schamane mit Kater",
      "sprecher": "Schamane",
      "text": "Der Schamane kommt mit Kater, Trommel und mehr Toten im Gepäck als du in der Akte. Er bietet Geisterschicht an: Wer nachts Zeilen abarbeitet, spart morgens Leichen. Sein Kater betrifft nur ihn. Die Geister, sagt er, sind pünktlicher als dein Personal. Das ist kein Kompliment, das ist Buchhaltung.",
      "optionen": [
        {
          "text": "Geisterschicht buchen und Keller räumen",
          "effekte": {
            "geld": -200,
            "leichen": -8,
            "chaos": -5,
            "flags": [
              "geisterschicht"
            ]
          }
        },
        {
          "text": "Nur Beratung gegen Kopfweh übernehmen",
          "effekte": {
            "geld": -30,
            "flags": [
              "schamane_kater"
            ]
          }
        },
        {
          "text": "Ablehnen und auf den Müllwerker setzen",
          "effekte": {
            "chaos": 3,
            "flags": [
              "schamane_abgelehnt"
            ]
          }
        }
      ]
    },
    {
      "id": "sprengweste",
      "akt": 5,
      "art": "karte",
      "titel": "Sprengwesten-Notknopf",
      "sprecher": "Waffen-Willi",
      "text": "Willi zeigt dir den Notknopf für den Ernstfall. Ein Druck, ein Bewohner weniger, die Meute um ein ganzes Feld ärmer. Ruf minus zehn, Chaos plus zehn, Bilanz gelogen in beide Richtungen. Willi sagt: Nur für Nächte, in denen der Zaun nicht reicht. Er hat gesagt, nur für solche Nächte.",
      "optionen": [
        {
          "text": "Notknopf kaufen und für den Ernstfall bereithalten",
          "effekte": {
            "geld": -250,
            "gewaltpegel": 5,
            "flags": [
              "sprengweste_gekauft"
            ]
          }
        },
        {
          "text": "Knopf nur testen, ohne ihn zu scharf zu schalten",
          "effekte": {
            "geld": -40,
            "chaos": 2,
            "flags": [
              "sprengweste_getestet"
            ]
          }
        },
        {
          "text": "Ablehnen und auf Wache und Zaun vertrauen",
          "effekte": {
            "flags": [
              "sprengweste_abgelehnt"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_06",
      "akt": 6,
      "art": "story",
      "titel": "Hermann und der Landrat",
      "sprecher": "Hermann",
      "text": "Sechste Begegnung, jetzt steht Hermann neben dem Landratsplakat und schaut dich an wie ein Spiegel. Er sagt: Zwei Chefs, ein Bus. Dann geht er, und das Plakat nickt fast mit. Der Landrat weiß von nichts. Oder er weiß von allem und lächelt deshalb so sicher.",
      "optionen": [
        {
          "text": "Nach dem Bus fragen",
          "effekte": {
            "flags": [
              "hermann_begegnung_6"
            ]
          }
        },
        {
          "text": "Landrat beobachten und nichts sagen",
          "effekte": {
            "chaos": 2,
            "flags": [
              "hermann_begegnung_6"
            ]
          }
        },
        {
          "text": "Frau Kessler die Szene melden",
          "effekte": {
            "flags": [
              "hermann_begegnung_6"
            ]
          }
        }
      ]
    },
    {
      "id": "bornemann_anhoerung",
      "akt": 6,
      "art": "boss",
      "titel": "Boss: Dr. Bornemann, Anhörung",
      "sprecher": "Landrat Dr. Bornemann",
      "text": "Runde eins gegen Dr. Bornemann: die Anhörung. Er sitzt hinter Akten, lächelt hinter Paragraphen und fragt nach Belegen, die du nicht hast, weil du sie nie hattest haben müssen. Jeder Satz von ihm klingt nach Outlet. Deine Antwort entscheidet, ob die zweite Runde ein Wahlkampf oder ein Begräbnis wird.",
      "texteNachStufe": {
        "0": "Dr. Bornemann führt die Anhörung ruhig und zählt deine Belege. Er bittet um Zahlen, Pläne und eine Erklärung für die letzten Monate.",
        "2": "Bornemann lächelt und zählt deine Scheißbelege laut vor: nichts, nichts und nochmal nichts. Er will dein Outlet, er will deine Zahlen, er will dich klein. Beiß zurück."
      },
      "optionen": [
        {
          "text": "Mit Zahlen und Steuerwochen antworten",
          "effekte": {
            "papiere": 3,
            "ruf": 3,
            "flags": [
              "anhoerung_bestanden"
            ]
          }
        },
        {
          "text": "Auf Zeit spielen und Nachweise versprechen",
          "effekte": {
            "chaos": 2,
            "flags": [
              "anhoerung_vertagt"
            ]
          }
        },
        {
          "text": "Konfrontieren und Outlet-Pläne angreifen",
          "effekte": {
            "chaos": 5,
            "ruf": -3,
            "flags": [
              "anhoerung_eskaliert"
            ]
          }
        }
      ]
    },
    {
      "id": "bornemann_wahlkampf",
      "akt": 6,
      "art": "boss",
      "titel": "Boss: Dr. Bornemann, Wahlkampf",
      "sprecher": "Landrat Dr. Bornemann",
      "text": "Runde zwei: Wahlkampf. Der Landrat braucht Stimmen, du brauchst Ruhe, und Hesepe braucht beides nicht gleichzeitig. Plakate, Reden, Versprechen an alle, die zuhören. Dein Ruf über achtzig bringt Spenden und Punkte, dein Ruf unter zwanzig bringt die Meute zurück auf die Bühne.",
      "optionen": [
        {
          "text": "Wahlkampf mit eigenem Ruf mitbestreiten",
          "effekte": {
            "ruf": 4,
            "geld": 150,
            "flags": [
              "wahlkampf_gespielt"
            ]
          }
        },
        {
          "text": "Bornemann reden lassen und abwarten",
          "effekte": {
            "chaos": 2,
            "flags": [
              "wahlkampf_ausgesessen"
            ]
          }
        },
        {
          "text": "Outlet verhindern und selbst Flagge zeigen",
          "effekte": {
            "chaos": 6,
            "ruf": -2,
            "flags": [
              "wahlkampf_eskaliert"
            ]
          }
        }
      ]
    },
    {
      "id": "bornemann_steuerpruefung",
      "akt": 6,
      "art": "boss",
      "titel": "Boss: Dr. Bornemann, Steuerprüfung",
      "sprecher": "Landrat Dr. Bornemann",
      "text": "Runde drei: die Steuerprüfung. Der Landrat schickt seinen besten Rechner, und der rechnet, bis es wehtut. Aktenstau, Strafen, Kopfpauschalen: Alles steht auf dem Tisch, alles hat ein Vorzeichen. Wer hier sauber bleibt, bleibt Heimleiter. Wer hier fällt, wird zur Fußnote im Outlet-Prospekt.",
      "optionen": [
        {
          "text": "Sauber vorlegen und Prüfung bestehen",
          "effekte": {
            "geld": -50,
            "papiere": 4,
            "flags": [
              "steuerpruefung_bestanden"
            ]
          }
        },
        {
          "text": "Auf Kulanz und Gnade des Rechners hoffen",
          "effekte": {
            "geld": -150,
            "chaos": 3,
            "flags": [
              "steuerpruefung_kulanz"
            ]
          }
        },
        {
          "text": "Prüfung kippen und Verfahren riskieren",
          "effekte": {
            "chaos": 10,
            "ruf": -6,
            "flags": [
              "steuerpruefung_eskaliert"
            ]
          }
        }
      ]
    },
    {
      "id": "amtsbonus_karte",
      "akt": 6,
      "art": "karte",
      "titel": "Amtsbonus oder Amtsfluch",
      "sprecher": "Erzähler",
      "text": "Jede neue Amtsperiode würfelt Bonus und Fluch: Wahljahr, Bestochenes Bauamt, Fax mit Standby. Du darfst die Karten ansehen, aber nicht neu würfeln. Der Kreis sagt: So ist das Amt. Der Stempel sagt: Dann stempel halt damit.",
      "optionen": [
        {
          "text": "Bonuskarte annehmen und Periode starten",
          "effekte": {
            "flags": [
              "amtsbonus_angenommen"
            ]
          }
        },
        {
          "text": "Fluchkarte umdrehen und trotzdem starten",
          "effekte": {
            "chaos": 3,
            "flags": [
              "amtsfluch_angenommen"
            ]
          }
        },
        {
          "text": "Periode vertagen und Zahlen abwarten",
          "effekte": {
            "geld": -50,
            "flags": [
              "periode_vertagt"
            ]
          }
        }
      ]
    },
    {
      "id": "massenankunft",
      "akt": 7,
      "art": "story",
      "titel": "Massenankunft",
      "sprecher": "Erzähler",
      "text": "Der Bus kommt voll an und alle wollen rein, die Betten sind voll und die Papiere warten. Massenankunft heißt: Dein Heim entscheidet jetzt, ob Hesepe überfordert oder zu groß zum Schließen ist. Der Landkreis zahlt pro Kopf, die Nachbarschaft zählt Köpfe, und der Stempel muss schneller werden, als er kann.",
      "optionen": [
        {
          "text": "Alle aufnehmen und Betten sofort nachrüsten",
          "effekte": {
            "geld": -200,
            "betten": 8,
            "chaos": 5,
            "flags": [
              "massenankunft_aufgenommen"
            ]
          }
        },
        {
          "text": "Nur mit gültigem Bescheid einziehen lassen",
          "effekte": {
            "papiere": 3,
            "chaos": -2,
            "flags": [
              "massenankunft_gefiltert"
            ]
          }
        },
        {
          "text": "Überforderung melden und Bus weiterleiten",
          "effekte": {
            "ruf": -6,
            "chaos": 2,
            "flags": [
              "massenankunft_abgelehnt"
            ]
          }
        }
      ]
    },
    {
      "id": "abschiebe_bus",
      "akt": 7,
      "art": "story",
      "titel": "Der Abschiebe-Bus",
      "sprecher": "Erzähler",
      "text": "Heute fährt der Bus in die andere Richtung. Wer ohne Bescheid bleibt, geht, wer mit Bescheid bleibt, zählt doppelt, das ist die Buchhaltung des Kreises. Fast alle abgeschoben heißt leere Betten und weiterlaufende Verwaltungskosten. Der letzte Stempel dieses Tages gehört keinem von euch. Er gehört dem Bus.",
      "optionen": [
        {
          "text": "Alle Abzuschiebenden sauber ausbuchten",
          "effekte": {
            "papiere": 4,
            "ruf": -3,
            "flags": [
              "abschiebung_sauber"
            ]
          }
        },
        {
          "text": "Verfahren verschleppen und Zeit kaufen",
          "effekte": {
            "chaos": 5,
            "flags": [
              "abschiebung_verzoegert"
            ]
          }
        },
        {
          "text": "Kirchenasyl anbieten und Konfrontation suchen",
          "effekte": {
            "ruf": 5,
            "chaos": 6,
            "flags": [
              "kirchenasyl_angebot"
            ]
          }
        }
      ]
    },
    {
      "id": "kirchenasyl",
      "akt": 7,
      "art": "karte",
      "titel": "Kirchenasyl",
      "sprecher": "Erzähler",
      "text": "Die Gemeinde will Kirchenasyl, die Bewohner wollen Ruhe, der Landkreis will Pünktlichkeit. Kirchenasyl schützt für Tage und kostet Ruf bei allen, die Protokoll führen. Es schützt auch vor dem Bus, der nie beleidigt wird und nie wartet. Die Entscheidung steht im Flur und wartet auf deinen Stempel.",
      "optionen": [
        {
          "text": "Kirchenasyl gewähren und Gemeinde decken",
          "effekte": {
            "ruf": 6,
            "chaos": 4,
            "flags": [
              "kirchenasyl"
            ]
          }
        },
        {
          "text": "Ablehnen und Landkreis-Regeln durchsetzen",
          "effekte": {
            "ruf": -5,
            "papiere": 2,
            "flags": [
              "kirchenasyl_abgelehnt"
            ]
          }
        },
        {
          "text": "Verzögern und auf alle Seiten Rücksicht nehmen",
          "effekte": {
            "chaos": 3,
            "flags": [
              "kirchenasyl_vertagt"
            ]
          }
        }
      ]
    },
    {
      "id": "toiletten_notstand",
      "akt": 7,
      "art": "karte",
      "titel": "Toiletten-Notstand",
      "sprecher": "Frau Kessler",
      "text": "Die Toiletten rufen den Notstand aus, der nur zählt, weil niemand ihn erklären muss. Frau Kessler meldet: Zu viele Bewohner, zu wenige Kabinen, ein Zustand zwischen Skandal und Geographie. Der Skill Toiletten-Notstand macht aus dem Elend eine Infrastruktur. Billig ist er nicht. Sauber wird er nie.",
      "optionen": [
        {
          "text": "Notstand-Upgrade kaufen und Kabinen verdoppeln",
          "effekte": {
            "geld": -300,
            "chaos": -6,
            "ruf": 3,
            "flags": [
              "toiletten_notstand"
            ]
          }
        },
        {
          "text": "Nur Schlange ordnen und Zeiten festlegen",
          "effekte": {
            "chaos": 2,
            "flags": [
              "toiletten_ordnung"
            ]
          }
        },
        {
          "text": "Ignorieren und auf Gewöhnung hoffen",
          "effekte": {
            "chaos": 8,
            "ruf": -4,
            "flags": [
              "toiletten_chaos"
            ]
          }
        }
      ]
    },
    {
      "id": "hermann_07",
      "akt": 7,
      "art": "story",
      "titel": "Hermann und der letzte Bus",
      "sprecher": "Hermann",
      "text": "Siebte und letzte Begegnung. Hermann steht am Bus, die Tür offen, und sagt nur: Steig ein oder bleib. Er lächelt wie der Busfahrer, redet wie der Landrat und geht, bevor du antworten kannst. Wer alles gesehen hat, geht übrigens nie ganz. Er wartet nur an der nächsten Haltestelle.",
      "optionen": [
        {
          "text": "Ihn festhalten und die Wahrheit verlangen",
          "effekte": {
            "flags": [
              "hermann_begegnung_7"
            ]
          }
        },
        {
          "text": "Einsteigen und mitfahren, wohin der Bus fährt",
          "effekte": {
            "flags": [
              "hermann_begegnung_7",
              "bus_eingestiegen"
            ]
          }
        },
        {
          "text": "Bleiben, stempeln und das Heim halten",
          "effekte": {
            "flags": [
              "hermann_begegnung_7",
              "heim_gehalten"
            ]
          }
        }
      ]
    },
    {
      "id": "herr_k_geist",
      "akt": 7,
      "art": "story",
      "titel": "Herr K.s Geist",
      "sprecher": "Herr K.",
      "text": "Herr K. steht als Geist im Flur und schaut auf den Stempel, als wäre er ein alter Kollege. Er sagt: Ich habe im Keller verloren, was du im Hof gewinnst. Dann verschwindet er in Richtung Roulette, wo er ohnehin hingehört. Sein letzter Rat war eine Warnung. Sein vorletzter war ein Einsatz.",
      "texteNachStufe": {
        "0": "Herr K. erscheint als Geist im Flur und spricht ruhig über den Keller und den Stempel. Er verschwindet, bevor du antworten kannst.",
        "2": "Herr K. steht da wie ein nasser Sack und redet von Roulette und verlorenen Akten. Er war dein Vorgänger, du bist sein Fehler. Der Stempel fällt später von allein."
      },
      "optionen": [
        {
          "text": "Mit dem Geist über den Keller reden",
          "effekte": {
            "chaos": -3,
            "flags": [
              "herr_k_geist"
            ]
          }
        },
        {
          "text": "Geist ignorieren und weiterstempeln",
          "effekte": {
            "chaos": 3,
            "flags": [
              "herr_k_ignoriert"
            ]
          }
        },
        {
          "text": "Schamane holen und Flur räuchern lassen",
          "effekte": {
            "geld": -80,
            "chaos": -5,
            "flags": [
              "flur_geraeuchert"
            ]
          }
        }
      ]
    },
    {
      "id": "letzter_stempel",
      "akt": 7,
      "art": "story",
      "titel": "Der letzte Stempel",
      "sprecher": "Erzähler",
      "text": "Die finale Steuerwoche zählt Ruf, Chaos, Leichen und Papiere und schreibt die Summe auf ein Blatt, das niemand mehr lesen will. Dann fällt der letzte Stempel. Er klingt wie alle davor und doch anders, weil danach kein neuer Bescheid kommt. Das Heim gehört jetzt der Bilanz oder der Geschichte. Der Bus wartet bereits.",
      "texteNachStufe": {
        "0": "Der letzte Stempel fällt ruhig auf das Blatt. Die Steuerwoche ist gezählt, das Heim ist gezählt, der Rest ist Archiv.",
        "2": "Der letzte Stempel knallt aufs Papier, Scheiße, was für ein Lärm im Flur. Danach ist Ruhe, Akten zu, Bus da. Feierabend, du hast es geschafft oder vergessen."
      },
      "optionen": [
        {
          "text": "Stempel feierlich setzen und Bilanz ziehen",
          "effekte": {
            "flags": [
              "letzter_stempel"
            ]
          }
        },
        {
          "text": "Stempel kommentarlos setzen und nach Hause gehen",
          "effekte": {
            "chaos": -2,
            "flags": [
              "letzter_stempel"
            ]
          }
        },
        {
          "text": "Noch eine Seite stempeln, weil es so schön war",
          "effekte": {
            "chaos": 4,
            "flags": [
              "letzter_stempel"
            ]
          }
        }
      ]
    },
    {
      "id": "finale_steuerwoche",
      "akt": 7,
      "art": "boss",
      "titel": "Boss: Finale Steuerwoche",
      "sprecher": "Frau Kessler",
      "text": "Die finale Steuerwoche ist kein Gottesdienst mehr, sie ist ein Gericht mit Kaffeemaschine. Frau Kessler zählt, der Sachbearbeiter prüft, der Landrat wartet auf den Ausgang. Ruf über achtzig, Chaos unter neunzig, Leichen fast keine: Das ist der Weg zum Musterheim. Alles andere ist Geschichte mit Outlet.",
      "optionen": [
        {
          "text": "Sauber in die finale Woche gehen",
          "effekte": {
            "flags": [
              "finale_steuerwoche"
            ]
          }
        },
        {
          "text": "Mit Stau und Chaos trotzdem durchziehen",
          "effekte": {
            "chaos": 8,
            "ruf": -6,
            "flags": [
              "finale_risiko"
            ]
          }
        },
        {
          "text": "Woche verschieben und auf Rettung hoffen",
          "effekte": {
            "geld": -100,
            "chaos": 4,
            "flags": [
              "finale_vertagt"
            ]
          }
        }
      ]
    },
    {
      "id": "karte_essensplan",
      "akt": 1,
      "art": "karte",
      "titel": "Essensplan der Woche",
      "sprecher": "Küchenhilfe",
      "text": "Die Küche fragt, was es diese Woche gibt. Pansen-Pampe spart fünfzig Prozent und kostet einen Rufpunkt je Steuerwoche. Schnitzel-Diplomatie kostet mehr und kauft Ruhe. Der Speiseplan ist klein, sein Ruf ist groß, und das Mittagessen entscheidet öfter über den Flur als jede Rede.",
      "optionen": [
        {
          "text": "Pansen-Pampe servieren und sparen",
          "effekte": {
            "geld": 40,
            "ruf": -1,
            "flags": [
              "pansen_pampe"
            ]
          }
        },
        {
          "text": "Schnitzel-Diplomatie servieren",
          "effekte": {
            "geld": -60,
            "ruf": 3,
            "flags": [
              "schnitzel_diplomatie"
            ]
          }
        },
        {
          "text": "Kaffee statt Deutschkurs ausgeben",
          "effekte": {
            "geld": -20,
            "chaos": -2,
            "flags": [
              "kaffee_statt_kurs"
            ]
          }
        }
      ]
    },
    {
      "id": "karte_wlan",
      "akt": 2,
      "art": "karte",
      "titel": "WLAN-Wunsch der Bewohner",
      "sprecher": "Erzähler",
      "text": "Die Bewohner wollen WLAN wie andere Parteien Wahlen. Ohne Netz kein Kontakt nach Hause, mit Netz kein Kontakt zum Hausflur. Ein Router kostet Geld und kauft Stunden Ruhe, die du sonst mit Rufen bezahlst. Der Wunsch steht an der Wand, in Filzstift, dreimal unterstrichen.",
      "optionen": [
        {
          "text": "Router kaufen und Ruhe einkaufen",
          "effekte": {
            "geld": -90,
            "chaos": -4,
            "flags": [
              "wlan"
            ]
          }
        },
        {
          "text": "Ablehnen und auf Hausregeln verweisen",
          "effekte": {
            "chaos": 3,
            "ruf": -2,
            "flags": [
              "wlan_abgelehnt"
            ]
          }
        },
        {
          "text": "Halbe Stunde täglich an der Anmeldung erlauben",
          "effekte": {
            "chaos": -1,
            "flags": [
              "wlan_kompromiss"
            ]
          }
        }
      ]
    },
    {
      "id": "karte_spendenwelle",
      "akt": 2,
      "art": "schwelle",
      "titel": "Ruf über achtzig: Spenden",
      "sprecher": "Erzähler",
      "text": "Dein Ruf ist über achtzig gestiegen. Jetzt kommen Spenden, Einladungen und der Landkreis mit seinem Wahlkampfbonus. Wer beliebt ist, wird beschenkt, wer beschenkt wird, wird beobachtet. Frau Müller schreibt diesmal einen Dankesbrief. Es gibt ihn. Du hast ihn gelesen. Zweimal.",
      "optionen": [
        {
          "text": "Spenden annehmen und sichtbar verbauen",
          "effekte": {
            "geld": 150,
            "ruf": 3,
            "flags": [
              "spenden_welle"
            ]
          }
        },
        {
          "text": "Spenden verteilen und Ruhe bewahren",
          "effekte": {
            "geld": 50,
            "chaos": -3,
            "flags": [
              "spenden_verteilt"
            ]
          }
        },
        {
          "text": "Spenden ablehnen, um unabhängig zu bleiben",
          "effekte": {
            "ruf": -2,
            "flags": [
              "spenden_abgelehnt"
            ]
          }
        }
      ]
    },
    {
      "id": "karte_chaos_skandal",
      "akt": 4,
      "art": "schwelle",
      "titel": "Chaos über achtzig",
      "sprecher": "Erzähler",
      "text": "Chaos über achtzig heißt: Alle sechzig Sekunden ein Skandal, ein Brief, ein Anruf, ein Gerücht mit Unterschrift. Die Nachtschicht zählt die Ereignisse wie Rosenkranzperlen. Senke das Chaos, oder der Skandal wird zur Dienstplansparte. Bei hundert kommt das Gesundheitsamt. Das hat dann schon den Schlüssel.",
      "optionen": [
        {
          "text": "Chaos sofort senken und Wache verstärken",
          "effekte": {
            "geld": -100,
            "chaos": -15,
            "flags": [
              "chaos_gesenkt"
            ]
          }
        },
        {
          "text": "Skandale aussitzen und Protokoll führen",
          "effekte": {
            "chaos": 5,
            "flags": [
              "skandal_protokoll"
            ]
          }
        },
        {
          "text": "Chaos als Marketing nutzen und Presse einladen",
          "effekte": {
            "chaos": 10,
            "geld": 100,
            "flags": [
              "skandal_presse"
            ]
          }
        }
      ]
    },
    {
      "id": "karte_dorffest",
      "akt": 2,
      "art": "karte",
      "titel": "Dorffest Hesepe",
      "sprecher": "Frau Müller",
      "text": "Das Dorffest bittet um Helfer, Kuchen und gute Nachbarschaft. Wer mitmacht, kauft Ruf um Preise, die kein Landkreis kennt. Wer fehlt, wird besprochen, und zwar in der Reihenfolge, in der man fehlt. Frau Müller lächelt heute besonders schriftlich.",
      "optionen": [
        {
          "text": "Helfer und Kuchen schicken",
          "effekte": {
            "geld": -50,
            "ruf": 6,
            "flags": [
              "dorffest_helfer"
            ]
          }
        },
        {
          "text": "Nur Kuchen schicken und zu Hause bleiben",
          "effekte": {
            "geld": -20,
            "ruf": 2,
            "flags": [
              "dorffest_kuchen"
            ]
          }
        },
        {
          "text": "Fest auslassen und Hof sauber halten",
          "effekte": {
            "ruf": -3,
            "chaos": -2,
            "flags": [
              "dorffest_ausgelassen"
            ]
          }
        }
      ]
    }
  ]
};

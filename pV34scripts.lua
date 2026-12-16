-- Asylheim PS2: Skriptschicht (Missionen, Story, Side-Events, Werte).
-- Wird von der Disc als SCRIPTS.LUA geladen (Fallback host:scripts.lua,
-- sonst die eingebauten Standardwerte in C++). Harte Regeln wie der
-- Waffen-Schutz bleiben in C++ und sind hier nicht veraenderbar.
-- C++ liest CFG nach dem Laden; on_event(name, a, b) wird von C++
-- bei den Kernschleifen aufgerufen (Steuerwoche, Bankkredit,
-- Synagoge, Checkpoint, Waffen-Schutz, Roulette ausgeloest).

CFG = {
  -- Ruhiges GTA-Tempo: Steuerwoche 8 Minuten, voller Tag 30 Minuten
  -- (75 Echtsekunden je Spielstunde), ein Ziel bleibt 6 Minuten.
  steuer_woche_sek = 480,
  woche_sekunden = 480,
  tag_dauer_sek = 1800,
  ziel_dauer_sek = 360,
  wochengeld_pro_bewohner = 2,
  betreuer_kosten = 30,
  zuweisungs_kosten = 5,
  beschwerde_antwort = 10,
  beschwerde_zahlen = 18,
  anzeige_zahlen = 30,
  bankkredit_limit = 30,
  bankkredit_an = true,
  synagoge_belohnung_geld = 30,
  synagoge_belohnung_ruf = 3,
  synagoge_ruf_kosten = 5,
  synagoge_wiederholung = 360,
  -- Dorfwelt Hesepe: Kaufpreise und Liefer-Belohnungen. Die Marge
  -- (Lieferung minus Kauf) ist immer positiv und wird im Spiel gezeigt:
  -- Reinigung 15->20 (+5), Werkzeug 22->28 (+6), Essen 12->16 (+4),
  -- Sprit 18->24 (+6).
  dorf_bank_kredit = 50,
  dorf_bank_strafe = 60,
  dorf_reinigung = 15,
  dorf_werkzeug = 22,
  dorf_essen = 12,
  dorf_sprit = 18,
  -- Waffen fuer die 4 Slots (0 Faust immer, 3 Pistole vom Beamten):
  -- Messer und Schlaeger kauft man im Baumarkt (SELECT waehlen,
  -- KREIS kaufen); der Kauf bleibt im Checkpoint gespeichert.
  preis_messer = 25,
  preis_schlaeger = 40,
  -- GTA-Anim/Radio: Wippen-Staerke in Prozent (0 = aus) und
  -- Start-Sender des Bulli-Radios (0 aus, 1 Hesepe, 2 Bramsche,
  -- 3 Nachtschicht; waehrend der Fahrt mit R1 wechseln).
  anim_bob_prozent = 100,
  radio_start_mode = 0,
  dorf_liefer_reinigung = 20,
  dorf_liefer_werkzeug = 28,
  dorf_liefer_kueche = 16,
  dorf_liefer_fahrzeug = 24,
  -- Incremental-Upgrades an Werkbank/Anmeldung (DREIECK waehlen, KREUZ kaufen).
  upgrade_betten = 45,
  upgrade_tempo = 55,
  upgrade_bot = 80,
  upgrade_qualitaet = 65,
  telefon_erster_anruf = 60,
  telefon_wiederholung = 300,
  -- Group #5: Landkreis-Schal-Pflicht (Ausloesung bei der Steuerpruefung
  -- wenn Ruf < kartoffel_ruf_schwelle oder Tageskreis < 3/6; Lohn 3 Cent).
  kartoffel_min = 22,
  kartoffel_max = 38,
  kartoffel_sek = 4.5,
  kartoffel_lohn_cent = 3,
  kartoffel_ruf_schwelle = 55,
  kartoffel_lv1 = 45,
  kartoffel_lv2 = 95,
  kartoffel_lv3 = 190,
  kartoffel_lv4 = 360,
  kartoffel_lv5 = 650,
  -- Group #6: Herr Eisencode Staatsbesuch (5-Minuten-Frist, sonst
  -- Codebeutel-Strafe). Chance je Synagogen-Ausloesung in Prozent.
  eisencode_chance = 50,
  eisencode_sek = 300,
  eisencode_bonus_geld = 35,
  eisencode_bonus_ruf = 6,
  eisencode_strafe_geld = 30,
  eisencode_strafe_ruf = 10,
  -- Illegales Roulette (Halle): alle 210 s (erster Tisch nach 120 s) in
  -- Kueche, Schlafraum oder WC/Duschen. Melden: Security raeumt (Sirene),
  -- aber Landkreis-Strafe 25 EUR, Ruf -8, Beschwerde moeglich (30 %).
  -- Spielen: europaeisches Rad 0..36 - Rot/Schwarz 1:1 (18/37), Null 35:1
  -- (1/37). Gewinne heizen die Aggression an (Schwelle 60) -> Abwehr in
  -- 5 s (12 Taps). Abwehr verloren: 35 % Raub + 20 s beschmutzt (Duschen
  -- loescht, Arbeit langsamer). Keine Waffen in der Abwehr (feste C++-Regel).
  roulette_intervall_sek = 210,
  roulette_erster_sek = 120,
  roulette_zeit_sek = 120,
  roulette_melde_strafe = 25,
  roulette_melde_ruf = -8,
  roulette_aggr_schwelle = 60,
  roulette_raub_prozent = 35,
  roulette_beschmutzt_sek = 20, -- Tap-Verlust-Beschmutzung (Dusche loescht)
  roulette_abwehr_taps = 12,
  roulette_beschwerde_chance = 30,
  roulette_einsatz1 = 5,
  roulette_einsatz2 = 10,
  roulette_einsatz3 = 20,
  -- Incremental-Kern: 4 Personalrollen (je Stufe, Lv 0..3) und 10
  -- Heim-Meilensteine (je +5 % dauerhaftes Einkommen, max. x1.50).
  -- Passive EUR/min je Stufe: Kueche 6/12/20, Putz 5/10/18,
  -- Sach 12/25/45 (mit Ruf-Skala); Sicherheit gibt Zeit/Risiko statt EUR.
  personal_kueche = 120,
  personal_putz = 140,
  personal_sicherheit = 180,
  personal_sach = 220,
  personal_kueche_eur1 = 6,
  personal_kueche_eur2 = 12,
  personal_kueche_eur3 = 20,
  personal_putz_eur1 = 5,
  personal_putz_eur2 = 10,
  personal_putz_eur3 = 18,
  personal_sach_eur1 = 12,
  personal_sach_eur2 = 25,
  personal_sach_eur3 = 45,
  personal_kueche_sek1 = 20,
  personal_kueche_sek2 = 14,
  personal_kueche_sek3 = 10,
  personal_putz_reinig_sek1 = 30,
  personal_putz_reinig_sek2 = 25,
  personal_putz_reinig_sek3 = 20,
  personal_putz_ruf_sek = 45,
  personal_sach_sek1 = 45,
  personal_sach_sek2 = 30,
  personal_sach_sek3 = 20,
  personal_sicherheit_zeit_prozent = 40,
  meilenstein_geld1 = 100,
  meilenstein_geld4 = 500,
  meilenstein_geld7 = 1500,
  meilenstein_geld9 = 3000,
  meilenstein_ruf = 85,
  meilenstein_bonus_prozent = 5,
  -- Story-Ausbau (Kapitel 11..15) und Bewohner-Mikro-Aufgaben: alle
  -- 150 s (erste Bitte nach 45 s) meldet sich ein Bewohner mit einer
  -- kurzen Bitte; nie ueber Modal, Synagoge, Roulette oder die
  -- Kartoffelpflicht. Zeitlimit 90 s, Ablauf setzt nur die Hilfs-Serie
  -- (0..6, je Schritt +5 %, hoechstens x1.30) sanft zurueck. Erledigung:
  -- 18..38 EUR und 3..5 Ruf als Basis (Faktoren in C++).
  -- Kap. 11 Hesepe-Integration: 3 Dorfeinkaeufe und Ruf >= 72.
  -- Kap. 12 Landkreis-Audit: voller Tageskreis und keine Beschwerde.
  -- Kap. 13 Nachbarschaftsfest: Bedarfs-Schnitt >= 70 und Kueche voll.
  -- Kap. 14 Musterheim: Personal da, Ruf >= 85, 500 EUR, 3 Ausbau-Stufen.
  -- Kap. 15 Heim-Meister: 1500 EUR und 8 Mikro-Aufgaben; +15 % fuer immer.
  mikro_intervall_sek = 150,
  mikro_dauer_sek = 90,
  mikro_erster_sek = 45,
  kapitel11_kaeufe = 3,
  kapitel11_ruf = 72,
  kapitel13_need = 70,
  kapitel14_ruf = 85,
  kapitel14_geld = 500,
  kapitel14_upgrades = 3,
  kapitel15_geld = 1500,
  kapitel15_mikro = 8,

  -- Privates Vermoegen: Haus/Auto in Hesepe, Ueberfall, Folgestoerung
  -- mit Entzug und Rehab-Seminare. Alle Preise, Chancen und Dauern
  -- stehen hier; C++ haelt nur die harten Regeln fest.
  priv_haus_stufe1 = 350,
  priv_haus_stufe2 = 900,
  priv_haus_stufe3 = 2200,
  priv_auto_stufe1 = 250,
  priv_auto_stufe2 = 750,
  priv_auto_stufe3 = 1800,
  ueberfall_basis_pct = 1,
  ueberfall_skala = 1200,
  ueberfall_max_pct = 65,
  folge_chance_pct = 70,
  raub_verhandeln_pct = 55,
  raub_abwehr_basis_pct = 45,
  raub_abwehr_stamina_pct = 30,
  raub_flucht_pct = 65,
  raub_teil_pct = 10,
  raub_diebstahl_pct = 25,
  raub_schaden_pct = 20,
  seminar_kosten = 1500,
  seminar_tage = 3,
  gutachten_erfolg_pct = 60,
  entzug_dauer_sek = 180,
  zig_kosten = 5,
  alkohol_kosten = 3,
  bier_kosten = 3, -- Bier (Nahversorger/Tankstelle)
  wodka_kosten = 12, -- Wodka (Tankstelle)
  rasier_kosten = 15, -- Rasiermesser (Baumarkt)
  haus_schlaf_ruf = 2,
  haus_essen_ruf = 1,
  haus_dusche_ruf = 1,
  -- Tanz-Side-Event (100% gewaltfrei): Schlangenfloete und 70s-Retro-
  -- Bollywood-Tanz in der Halle, in 3 Schritten beruhigt (KREUZ/KREIS
  -- am Hallenmittelpunkt): Regeln erklaeren, Ruhe-/Musikzeiten
  -- festlegen, Holzstock-Zone abstecken. Nie ueber Modal/Synagoge/
  -- Beschwerden. Gewalt gegen Bewohner bleibt C++-geschuetzt.
  tanz_event_intervall = 270,
  tanz_belohnung_geld = 12,
  tanz_belohnung_ruf = 3,
  -- Essence-App: Landkreis-Sterne aus der Bedarfs-Pyramide (Ruhe,
  -- Essen, Schlaf, Sauberkeit, Privatsphaere, Musik, Anerkennung)
  -- plus geloeste Events und Sauberkeit. Ab 4.2 Wochenbonus, unter
  -- 2.5 Ruf-Verlust und Landkreis-Strafe bei der Steuerpruefung.
  essence_bonus_ab = 4.2,
  essence_strafe_unter = 2.5,
  -- Heim-Bulli-Umbau (Tankstelle/Werkstatt, je Stufe 0..3): Kofferraum
  -- 3/5/7/10 Kisten (+15% Fuhrenbonus ab Lv2), Tank 100/130/170/220
  -- (Verbrauch -25/-45/-60%), Motor-Tempo +18/+35/+52%.
  bulli_kofferraum1 = 90,
  bulli_kofferraum2 = 180,
  bulli_kofferraum3 = 320,
  bulli_tank1 = 75,
  bulli_tank2 = 150,
  bulli_tank3 = 280,
  bulli_motor1 = 110,
  bulli_motor2 = 220,
  bulli_motor3 = 380,
  -- Wetterzyklus KLAR/BEWOELKT/REGEN: Wechsel alle 240 Echtsekunden
  -- (weich geblendet; Regen-Streifen nur draussen in der 2D-Anzeige).
  wetter_wechsel_sek = 240,
  leergut479_sek = 240, -- Leergut ab Einstieg in den Heim-Bulli
}

-- Zehn spielbare Missionen (C++ trackt den Abschluss und zahlt die
-- Belohnung; diese Liste ist die Anzeige- und Doku-Quelle):
--   tageskreis: einen vollen Tageskreis (6 Stationen) schaffen
--   betreuer:   ersten Betreuer einstellen
--   dorf:       erste Dorflieferung im Heim abgeben
--   steuer:     erste Steuerwoche bestehen (Pruefung bestaetigen)
--   upgrade:    erstes Upgrade kaufen
--   synagoge:   Synagoge ohne Gewalt sichern (Eindringlinge vertreiben)
--   kredit:     Bankkredit vollstaendig tilgen (START bezahlt)
--   betten:     Betten-Ausbau kaufen, LEYLA zieht ein
--   steuer2:    zweite Steuerwoche fehlerfrei abschliessen
--   legende:    Rang HESEPE-LEGENDE erreichen (Umsatz/Missionen/Ruf)
MISSIONEN = {
  { id = "tageskreis", titel = "Tageskreis schaffen" },
  { id = "betreuer",   titel = "Ersten Betreuer einstellen" },
  { id = "dorf",       titel = "Erste Dorflieferung abgeben" },
  { id = "steuer",     titel = "Steuerwoche bestehen" },
  { id = "upgrade",    titel = "Erstes Upgrade kaufen" },
  { id = "synagoge",   titel = "Synagoge ohne Gewalt sichern" },
  { id = "kredit",     titel = "Bankkredit tilgen" },
  { id = "betten",     titel = "Betten-Ausbau: Bewohner zieht ein" },
  { id = "steuer2",    titel = "Zweite Steuerwoche sauber" },
  { id = "legende",    titel = "Rang HESEPE-LEGENDE erreichen" },
}

-- Storyline: 15 Kapitel in fester Reihenfolge (Anzeige- und Doku-
-- Quelle). Die Kernstory 1..6 schaltet C++ storyCheck weiter, sobald
-- die Bedingung erfuellt ist; Missionen oben bleiben frei spielbar.
-- Der Ausbau (Kapitel 7..15) laeuft ueber denselben Bogen: Kapitel
-- 7..10 sind die restlichen Missionen als Kapitel, Kapitel 11..15
-- sind die neuen Midgame-/Endgame-Ziele (Regeln in gta_story_missions.h,
-- Schwellen oben in der CFG). Danach freies Spiel; Kapitel 15 schaltet
-- das dauerhafte HEIM-MEISTER-Prestige (+15 %) frei.
--   1 ankommen:  erste Tageskreis-Station per KREUZ
--   2 papiere:   erste Papierarbeit fertig + erster Betreuer da
--   3 dorf:      erste Dorflieferung im Heim abgeben
--   4 ausbau:    erstes Upgrade kaufen
--   5 synagoge:  Synagoge ohne Gewalt sichern
--   6 steuer:    erste Steuerwoche bestehen (Pruefung per KREUZ)
--   7 kredit:    Bankkredit vollstaendig tilgen (START bezahlt)
--   8 betten:    Betten-Ausbau kaufen, LEYLA zieht ein
--   9 steuer2:   zweite Steuerwoche fehlerfrei abschliessen
--  10 legende:   Rang HESEPE-LEGENDE erreichen (Umsatz/Missionen/Ruf)
--  11 hesepe:    Dorfeinkaeufe in Hesepe + Ruf >= 72
--  12 audit:     voller Tageskreis + keine offene Beschwerde
--  13 fest:      Bedarfs-Schnitt hoch + Kueche versorgt
--  14 musterheim: Personal + Ruf >= 85 + Kasse/Ausbau solide
--  15 meister:   grosses Finale, HEIM-MEISTER-Prestige +15 % dauerhaft
STORY = {
  { id = "ankommen",  titel = "ANKOMMEN" },
  { id = "papiere",   titel = "PAPIERE UND BETREUER" },
  { id = "dorf",      titel = "DORF VERSORGEN" },
  { id = "ausbau",    titel = "HEIM AUSBAUEN" },
  { id = "synagoge",  titel = "SYNAGOGE SICHERN" },
  { id = "steuer",    titel = "STEUERWOCHE BESTEHEN" },
  { id = "kredit",     titel = "KREDIT TILGEN" },
  { id = "betten",     titel = "BETTEN-AUSBAU" },
  { id = "steuer2",    titel = "ZWEITE STEUERWOCHE" },
  { id = "legende",    titel = "HESEPE-LEGENDE" },
  { id = "hesepe",     titel = "HESEPE-INTEGRATION" },
  { id = "audit",      titel = "GROSSES LANDKREIS-AUDIT" },
  { id = "fest",       titel = "NACHBARSCHAFTSFEST" },
  { id = "musterheim", titel = "MUSTERHEIM-AUSZEICHNUNG" },
  { id = "meister",    titel = "HEIM-MEISTER-FINALE" },
}

local wochen = 0
local synagogen_geloest = 0
local kredite = 0
local dorf_kaeufe = 0
local dorf_lieferungen = 0
local missionen_geschafft = 0
local rang = 0
local hup_e = 0
local fussgaenger_tips = 0
local einzeiler = 0
local roulette_meldungen = 0
local roulette_raeube = 0
local tanz_geloest = 0
local tanz_ignoriert = 0
local essence_strafen = 0
local mikro_geschafft = 0
local mikro_ablauf = 0
local story_ausbau = 0

function on_event(name, a, b)
  if name == "kontrolle479" or name == "bank479" or name == "leergut479" then
    spiel_log("Hesepe " .. name .. " / Etappe " .. tostring(a) .. " / Wert " .. tostring(b))
    return
  end
  if name == "boot" then
    spiel_log("Lua bereit: Woche " .. tostring(a) .. "s, Startgeld " .. tostring(b))
  elseif name == "tax_week" then
    wochen = wochen + 1
    spiel_log("Lua: Steuerwoche " .. tostring(a) .. " geprueft, Busse " .. tostring(b) .. " (Woche " .. tostring(wochen) .. ")")
  elseif name == "bank_credit" then
    kredite = kredite + 1
    spiel_log("Lua: Bankkredit " .. tostring(a) .. " EUR verbucht, offen als Strafe (Kredit Nr. " .. tostring(kredite) .. ")")
  elseif name == "caregiver_hired" then
    spiel_log("Lua: Betreuer fuer " .. tostring(a) .. " EUR eingestellt, Geld " .. tostring(b))
  elseif name == "synagogue_triggered" then
    spiel_info("Eindringlinge in der Synagoge: Besen und Knoblauch holen")
  elseif name == "synagogue_resolved" then
    synagogen_geloest = synagogen_geloest + 1
    spiel_log("Lua: Synagoge vertreiben gelungen: +" .. tostring(a) .. " EUR, +" .. tostring(b) .. " Ruf (Nr. " .. tostring(synagogen_geloest) .. ")")
  elseif name == "synagogue_timeout" then
    spiel_log("Lua: Synagoge-Zeitlimit erreicht, Eindringlinge abgezogen (kein Lohn)")
  elseif name == "potato_assigned" then
    spiel_log("Lua: Landkreis-Schalpflicht: " .. tostring(a) .. " Kartoffeln, Lohn 0,03 EUR (Woche " .. tostring(b) .. ")")
  elseif name == "potato_done" then
    spiel_log("Lua: Schalpflicht erledigt: " .. tostring(a) .. " Kartoffeln, Lohn " .. tostring(b) .. " Cent")
  elseif name == "peeler_bought" then
    spiel_log("Lua: Schaler gekauft: Stufe " .. tostring(a) .. " fuer " .. tostring(b) .. " EUR")
  elseif name == "eisencode_announced" then
    spiel_info("Herr Eisencode kuendigt einen Staatsbesuch an: Synagoge sichern")
  elseif name == "eisencode_success" then
    spiel_log("Lua: Eisencode-Besuch geschafft: +" .. tostring(a) .. " EUR, +" .. tostring(b) .. " Ruf")
  elseif name == "eisencode_timeout" then
    spiel_log("Lua: Eisencode-Frist abgelaufen: Codebeutel-Strafe " .. tostring(a) .. " EUR, Ruf " .. tostring(b))
  elseif name == "checkpoint_saved" then
    spiel_log("Lua: Checkpoint gespeichert bei " .. tostring(a) .. "/" .. tostring(b))
  elseif name == "weapon_blocked" then
    spiel_log("Lua: Waffen-Schutz ausgeloest (C++-Regel), Art " .. tostring(a))
  elseif name == "weapon_buy" then
    spiel_log("Lua: Waffe Slot " .. tostring(a) .. " im Baumarkt gekauft, Geld " .. tostring(b))
  elseif name == "weapon_slot" then
    spiel_log("Lua: Waffenslot " .. tostring(a) .. " gewaehlt, Munition " .. tostring(b))
  elseif name == "village_talk" then
    spiel_log("Lua: Dorf-Gespraech Haus " .. tostring(a) .. ", Geld " .. tostring(b))
  elseif name == "village_buy" then
    dorf_kaeufe = dorf_kaeufe + 1
    spiel_log("Lua: Dorfkauf Haus " .. tostring(a) .. " fuer " .. tostring(b) .. " EUR (Kauf Nr. " .. tostring(dorf_kaeufe) .. ")")
  elseif name == "village_bank" then
    spiel_log("Lua: Dorf-Bankkredit " .. tostring(a) .. " EUR gutgeschrieben, Geld " .. tostring(b))
  elseif name == "phone_call" then
    spiel_log("Lua: Telefon-Anruf Nr. " .. tostring(a) .. ", Geld " .. tostring(b))
  elseif name == "village_deliver" then
    dorf_lieferungen = dorf_lieferungen + 1
    spiel_log("Lua: Lieferung " .. tostring(a) .. " im Heim, +" .. tostring(b) .. " EUR (Nr. " .. tostring(dorf_lieferungen) .. ")")
  elseif name == "tageskreis_complete" then
    spiel_log("Lua: Tageskreis geschafft, Geld " .. tostring(a) .. ", Ruf " .. tostring(b))
  elseif name == "upgrade_bought" then
    spiel_log("Lua: Upgrade Nr. " .. tostring(a) .. " jetzt Stufe " .. tostring(b))
  elseif name == "story_chapter" then
    spiel_log("Lua: Story-Kapitel Nr. " .. tostring(a) .. " fertig, weiter mit Nr. " .. tostring(b))
  elseif name == "mission_done" then
    missionen_geschafft = missionen_geschafft + 1
    spiel_log("Lua: Mission Nr. " .. tostring(a) .. " geschafft (" .. tostring(b) .. "/10)")
  elseif name == "rank_up" then
    rang = a
    spiel_log("Lua: Rang-Aufstieg auf Stufe " .. tostring(a) .. ", Punkte " .. tostring(b))
  elseif name == "resident_join" then
    einzeiler = einzeiler + 1
    spiel_log("Lua: Neuer Bewohner eingezogen (Nr. " .. tostring(einzeiler) .. "), Bewohner gesamt " .. tostring(b))
  elseif name == "walker_talk" then
    fussgaenger_tips = fussgaenger_tips + 1
    spiel_log("Lua: Dorf-Tipp von Fussgaenger " .. tostring(a) .. " (Tipp Nr. " .. tostring(fussgaenger_tips) .. ")")
  elseif name == "traffic_honk" then
    hup_e = hup_e + 1
    spiel_log("Lua: Auto " .. tostring(a) .. " hupt bei x=" .. tostring(b) .. " (Hup Nr. " .. tostring(hup_e) .. ")")
  elseif name == "camera_toggle" then
    spiel_log("Lua: Kamera gewechselt, 3rd-Person " .. tostring(a))
  elseif name == "roulette_triggered" then
    spiel_info("Illegales Roulette in Raum " .. tostring(a) .. ": " .. tostring(b) .. "m - hingehen, melden oder spielen")
  elseif name == "roulette_spin" then
    spiel_log("Lua: Roulette-Drehung Zahl " .. tostring(a) .. ", Netto " .. tostring(b) .. " EUR")
  elseif name == "roulette_reported" then
    roulette_meldungen = roulette_meldungen + 1
    spiel_log("Lua: Roulette gemeldet: Strafe " .. tostring(a) .. " EUR, Ruf " .. tostring(b) .. " (Meldung Nr. " .. tostring(roulette_meldungen) .. ")")
  elseif name == "roulette_complaint" then
    spiel_log("Lua: Nach der Meldung droht eine Beschwerde (Raum " .. tostring(a) .. ", Geld " .. tostring(b) .. ")")
  elseif name == "roulette_scuffle" then
    spiel_info("Bewohner wuetend (Aggression " .. tostring(a) .. "): Abwehr! Schnell tippen")
  elseif name == "roulette_scuffle_won" then
    spiel_log("Lua: Abwehr gewonnen mit " .. tostring(a) .. " Taps, Geld " .. tostring(b))
  elseif name == "roulette_scuffle_lost" then
    roulette_raeube = roulette_raeube + 1
    spiel_log("Lua: Abwehr verloren: " .. tostring(a) .. " EUR geraubt, " .. tostring(b) .. "s beschmutzt (Raub Nr. " .. tostring(roulette_raeube) .. ")")
  elseif name == "roulette_dirty_cleared" then
    spiel_log("Lua: Beschmutzung an der Dusche weg, Geld " .. tostring(b))
  elseif name == "roulette_timeout" then
    spiel_log("Lua: Roulette-Tisch abgebaut (Raum " .. tostring(a) .. ")")
  elseif name == "staff_hired" then
    spiel_log("Lua: Personal Nr. " .. tostring(a) .. " jetzt Stufe " .. tostring(b))
  elseif name == "bulli_upgrade" then
    spiel_log("Lua: Bulli-Umbau Nr. " .. tostring(a) .. " jetzt Stufe " .. tostring(b))
  elseif name == "weather_change" then
    spiel_log("Lua: Wetter Zustand " .. tostring(a) .. " (0=Klar 1=Wolken 2=Regen)")
  elseif name == "milestone" then
    spiel_log("Lua: Meilenstein Nr. " .. tostring(a) .. " freigeschaltet (" .. tostring(b) .. "/10, +5% dauerhaft)")
  elseif name == "dance_triggered" then
    spiel_info("Musik und Tanz in der Halle: gewaltfrei beruhigen")
    spiel_log("Lua: Tanz gestartet, Taenzer " .. tostring(a) .. ", Schritt " .. tostring(b))
  elseif name == "dance_step" then
    spiel_log("Lua: Tanz-Schritt " .. tostring(a) .. " erledigt, weiter " .. tostring(b))
  elseif name == "dance_resolved" then
    tanz_geloest = tanz_geloest + 1
    spiel_log("Lua: Tanz beruhigt Nr. " .. tostring(tanz_geloest) .. ", +" .. tostring(b) .. " EUR")
  elseif name == "dance_timeout" then
    tanz_ignoriert = tanz_ignoriert + 1
    spiel_log("Lua: Tanz ignoriert Nr. " .. tostring(tanz_ignoriert) .. ", Beschwerde folgt")
  elseif name == "need_boost" then
    spiel_log("Lua: Bedarf nach Station " .. tostring(a) .. ", Schnitt " .. tostring(b))
  elseif name == "essence_week" then
    if b > 0 then essence_strafen = essence_strafen + 1 end
    spiel_log("Lua: Essence-Woche Sterne " .. tostring(a) .. ", Landkreis-Strafe " .. tostring(b) .. " EUR (Nr. " .. tostring(essence_strafen) .. ")")
  elseif name == "essence_bonus" then
    spiel_log("Lua: Essence-Bonus Woche " .. tostring(b) .. " bei " .. tostring(a) .. " Zehntel-Sternen")
  elseif name == "pause_open" then
    spiel_log("Lua: Pause-Uebersicht offen, Rang " .. tostring(a) .. ", Umsatz " .. tostring(b))
  elseif name == "priv_house_buy" then
    spiel_log("Lua: Privathaus Stufe " .. tostring(a) .. " gekauft, Geld " .. tostring(b))
  elseif name == "priv_car_buy" then
    spiel_log("Lua: Privatauto Stufe " .. tostring(a) .. " gekauft, Geld " .. tostring(b))
  elseif name == "robbery_triggered" then
    spiel_info("Ueberfall! Wohlstand " .. tostring(a) .. " EUR, Risiko " .. tostring(b) .. "% - entscheide dich!")
  elseif name == "robbery_resolved" then
    spiel_log("Lua: Ueberfall Wahl " .. tostring(a) .. ", gewonnen " .. tostring(b))
  elseif name == "stress_start" then
    spiel_info("Folge-Stoerung nach Ueberfall: Seminar an Beratung")
  elseif name == "withdrawal_start" then
    spiel_log("Lua: Entzug aktiv (Status " .. tostring(a) .. "), Geld " .. tostring(b))
  elseif name == "supply_buy" then
    spiel_log("Lua: Nachschub gekauft (Art " .. tostring(a) .. "), Geld " .. tostring(b))
  elseif name == "seminar_start" then
    spiel_log("Lua: Rehab-Seminar gebucht fuer " .. tostring(a) .. " EUR, Geld " .. tostring(b))
  elseif name == "seminar_checkin" then
    spiel_log("Lua: Seminar Check-in " .. tostring(a) .. " an Tag " .. tostring(b))
  elseif name == "assessment_pass" then
    spiel_log("Lua: Gutachten bestanden, geheilt, Geld " .. tostring(b))
  elseif name == "assessment_fail" then
    spiel_info("Gutachten nicht bestanden - Seminar muss neu gebucht werden")
  elseif name == "home_action" then
    spiel_log("Lua: Zuhause-Aktion " .. tostring(a) .. ", Geld " .. tostring(b))
  elseif name == "story_ext_chapter" then
    story_ausbau = story_ausbau + 1
    spiel_log("Lua: Story-Kapitel Nr. " .. tostring(a) .. "/15 fertig, Belohnung " .. tostring(b) .. " EUR (Ausbau-Schritt " .. tostring(story_ausbau) .. ")")
  elseif name == "micro_spawned" then
    spiel_info("Bewohner bittet um Hilfe (Art " .. tostring(a) .. "): einfach erledigen, kein Stress")
    spiel_log("Lua: Mikro-Aufgabe Art " .. tostring(a) .. " von Bewohner Nr. " .. tostring(b) .. " gestartet")
  elseif name == "micro_done" then
    mikro_geschafft = mikro_geschafft + 1
    spiel_log("Lua: Mikro-Aufgabe geschafft Nr. " .. tostring(mikro_geschafft) .. ": +" .. tostring(a) .. " EUR Basis, Hilfs-Serie " .. tostring(b) .. "/6")
  elseif name == "micro_timeout" then
    mikro_ablauf = mikro_ablauf + 1
    spiel_log("Lua: Mikro-Aufgabe Art " .. tostring(a) .. " abgelaufen (Nr. " .. tostring(mikro_ablauf) .. "), Serie zurueck auf 0 - kein Verlust")
  end
end

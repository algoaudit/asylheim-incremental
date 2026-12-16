// 518df: Arbeits-Kanaele per Stick-Bewegung abbrechen (518d) +
// Zielwarnung als kurze Einblendung ohne showMsg-Karte (518f).
// Eingebunden nach feat_518bc.h (Reihenfolge: V27 + 518bc + 518df).
// Stick: sk::pad.leftx/lefty ist bereits radial totzoniert (roh 0,2);
// |Stick| > 0,15 zaehlt als Bewegungsabsicht (wie moveInput in updateGame).

static int h518dfMove518(void) {
    float mx = sk::pad.leftx, my = sk::pad.lefty;
    return (mx * mx + my * my > 0.0225f) ? 1 : 0;
}

// Tages-Station: Fortschritt eines abgebrochenen Kanals merken und
// beim Neustart an derselben Station wieder aufnehmen (nichts doppelt:
// completeTagesStation laeuft nur ueber den normalen 1,0-Pfad).
static float h518dfTagesSavedProg = 0.0f;
static int h518dfTagesSavedStation = -1;

// Seminar: gleiches Muster je Tag (neuer Tag = frisch).
static float h518dfSemSavedProg = 0.0f;
static int h518dfSemSavedDay = -1000000;

// 518f Zielwarnung: eigene Einblendung statt showMsg (die alte
// showMsg-Karte wurde je Frame mit Ziel neu eingereiht/aufgefrischt
// und verstopfte die 512-Warteschlange). Text aus "ZIEL: <Name>".
static float h518dfAimTtl = 0.0f;
static char h518dfAimLine[44] = "";
static void h518dfAimShow518(const char *label) {
    const char *pre = "ZIEL: ";
    int p = 0;
    while (pre[p] && p < 43) { h518dfAimLine[p] = pre[p]; p++; }
    int q = 0;
    while (label && label[q] && p < 43) { h518dfAimLine[p] = label[q]; p++; q++; }
    h518dfAimLine[p] = 0;
    h518dfAimTtl = 0.6f;
}
static void h518dfTick518(float dt) {
    if (h518dfAimTtl > 0.0f) {
        h518dfAimTtl -= dt;
        if (h518dfAimTtl < 0.0f) h518dfAimTtl = 0.0f;
    }
}

// 518f Einsteigen (489) per Tastendruck ueberspringen: KREUZ/KREIS
// (steigende Flanke; TRIANGLE loest das Einsteigen selbst aus).
static int h518dfEntrySkip518(void) {
    static unsigned int prevB = 0;
    unsigned int nowB = (unsigned int)sk::pad.buttons;
    unsigned int edge = nowB & ~prevB;
    prevB = nowB;
    return (edge & ((unsigned int)sk::PADCROSS | (unsigned int)sk::PADCIRCLE)) ? 1 : 0;
}

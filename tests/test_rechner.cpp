// Einzeltests des Rechenkerns mit von Hand nachgerechneten Fällen
#include "mini_test.h"
#include "rechner.h"

using namespace pihkx;

static void testNoten()
{
    CHECK(noteAusPunkten(0) == Note::Ungenuegend);
    CHECK(noteAusPunkten(29) == Note::Ungenuegend);
    CHECK(noteAusPunkten(30) == Note::Mangelhaft);
    CHECK(noteAusPunkten(49) == Note::Mangelhaft);
    CHECK(noteAusPunkten(50) == Note::Ausreichend);
    CHECK(noteAusPunkten(66) == Note::Ausreichend);
    CHECK(noteAusPunkten(67) == Note::Befriedigend);
    CHECK(noteAusPunkten(80) == Note::Befriedigend);
    CHECK(noteAusPunkten(81) == Note::Gut);
    CHECK(noteAusPunkten(91) == Note::Gut);
    CHECK(noteAusPunkten(92) == Note::SehrGut);
    CHECK(noteAusPunkten(100) == Note::SehrGut);
}

static void testRunden()
{
    CHECK_EQ(Rechner::runde(99, 2), 50);   // 49,5 -> 50
    CHECK_EQ(Rechner::runde(98, 2), 49);
    CHECK_EQ(Rechner::runde(420, 8), 53);  // 52,5 -> 53
    CHECK_EQ(Rechner::runde(149, 3), 50);  // 49,67 -> 50
    CHECK_EQ(Rechner::runde(148, 3), 49);  // 49,33 -> 49
    CHECK_EQ(Rechner::runde(0, 3), 0);
}

static void testBeispielBogen()
{
    // Beispiel aus dem PIHK-Handbuch: T1 50, Doku 55, Präs. 55, T22 45, T23 40, WISO 55, MEP T22 59
    Rechner r;
    Eingabe e;
    e.teil1 = 50; e.doku = 55; e.praesentation = 55;
    e.schrift1 = 45; e.schrift2 = 40; e.wiso = 55;

    // ohne MEP: T22 und T23 mangelhaft -> nicht bestanden (Regel 3)
    Ergebnis ohne = r.bewerte(e);
    CHECK_EQ(ohne.werte.projekt, 55);
    CHECK(!ohne.bestehen.dreiBereicheAusreichend);
    CHECK(!ohne.bestehen.bestanden());
    CHECK(ohne.mepZulaessig[0]);    // T22: (2*45+100)/3 = 63 -> kann Ausschlag geben
    CHECK(ohne.mepZulaessig[1]);    // T23: (2*40+100)/3 = 60
    CHECK(!ohne.mepZulaessig[2]);   // WISO ist ausreichend

    e.mep = Mep::Schrift1;
    e.mepPunkte = 59;
    Ergebnis mit = r.bewerte(e);
    CHECK(mit.mepAngewendet);
    CHECK_EQ(mit.werte.schrift1, 50);           // (90+59)/3 = 49,67 -> 50
    CHECK_EQ(mit.teil2, 53);                    // (275+50+40+55)/8 = 52,5 -> 53
    CHECK_EQ(mit.gesamt, 52);                   // (100+275+145)/10 = 52
    CHECK(mit.bestehen.bestanden());

    // MEP-Simulation: ab 59 bestanden, darunter nicht
    auto sim = r.simuliereMep(e, Mep::Schrift1);
    CHECK_EQ(Rechner::bestandenAb(sim), 59);

    // Präsentations-Simulation mit eingerechneter MEP
    auto praes = r.simulierePraesentation(e);
    CHECK(!praes.empty());
    CHECK_EQ(praes.front().ab, 0);
    // ab 46: T21 = (55+46)/2 = 50,5 -> 51, Teil 2 = (255+50+40+55)/8 = 50, Gesamt = 50
    // bei 45: T21 = 50, Teil 2 = (250+145)/8 = 49,4 -> 49 -> nicht bestanden
    CHECK_EQ(Rechner::bestandenAb(praes), 46);
}

static void testMepNichtZulaessigWennBestanden()
{
    Rechner r;
    Eingabe e;
    e.teil1 = 60; e.doku = 70; e.praesentation = 70;
    e.schrift1 = 45; e.schrift2 = 60; e.wiso = 60;   // ein mangelhaft ist erlaubt
    Ergebnis erg = r.bewerte(e);
    CHECK(erg.bestehen.bestanden());
    CHECK(!erg.mepMoeglich());
    e.mep = Mep::Schrift1; e.mepPunkte = 100;
    CHECK(!r.bewerte(e).mepAngewendet);   // gewählte MEP wird ignoriert
    CHECK(r.simuliereMep(e, Mep::Schrift1).empty());
}

static void testMepKannNichtRetten()
{
    Rechner r;
    Eingabe e;
    e.teil1 = 50; e.doku = 20; e.praesentation = 20;  // Projekt ungenügend -> MEP hilft nicht
    e.schrift1 = 40; e.schrift2 = 60; e.wiso = 60;
    Ergebnis erg = r.bewerte(e);
    CHECK(!erg.bestehen.keinUngenuegend);
    CHECK(!erg.mepMoeglich());
}

static void testUngenuegendDurchMepBehebbar()
{
    Rechner r;
    Eingabe e;
    e.teil1 = 60; e.doku = 70; e.praesentation = 70;
    e.schrift1 = 25; e.schrift2 = 60; e.wiso = 60;   // T22 ungenügend
    CHECK(r.mepZulaessig(e, Mep::Schrift1));          // (50+100)/3 = 50
    e.mep = Mep::Schrift1; e.mepPunkte = 100;
    CHECK(r.bewerte(e).bestehen.bestanden());
    e.mepPunkte = 99;                                  // (50+99)/3 = 49,67 -> 50
    CHECK(r.bewerte(e).bestehen.bestanden());
    e.mepPunkte = 97;                                  // (50+97)/3 = 49 -> mangelhaft, aber nicht ungenügend
    CHECK(r.bewerte(e).bestehen.bestanden());          // ein mangelhaft erlaubt
}

static void testRegelwerke()
{
    CHECK(Regelwerk::standard().id == "FISI-2020");
    CHECK_EQ(static_cast<int>(Regelwerk::alle().size()), 4);
    for (const auto &rw : Regelwerk::alle()) {
        int summe = 0;
        for (const auto &b : rw.bereiche)
            summe += b.gewicht;
        CHECK_EQ(summe, 100);
        CHECK(Regelwerk::finde(rw.id) != nullptr);
    }
}

// Fälle aus echten IHK-Niederschriften (FISI, Winter 2025/26), anonymisiert:
// nur die Punktwerte und die von der IHK eingetragenen Ergebnisse.
struct NiederschriftFall {
    int t1, doku, praes, s1, s2, wiso;
    int projekt, teil2, gesamt;
    bool bestanden;
};

static void testNiederschriften()
{
    const NiederschriftFall faelle[] = {
        // Projekt (Doku*50+Präs*50):100, Teil 2 Summe:80, Gesamt (Summe T1 + Summe T2):100
        {29, 77, 67, 26, 15, 47, 72, 56, 51, false},  // 4480:80 = 56; 5060:100 = 50,6 -> 51
        {85, 79, 77, 80, 91, 75, 78, 80, 81, true},   // 6360:80 = 79,5 -> 80
        {79, 70, 58, 67, 67, 73, 64, 66, 69, true},   // 6850:100 = 68,5 -> 69
        {75, 52, 79, 63, 59, 70, 66, 65, 67, true},   // 6550:100 = 65,5 -> 66 (Projekt)
        {76, 92, 93, 66, 66, 87, 93, 86, 84, true},   // 92,5 -> 93; 6840:80 = 85,5 -> 86
    };
    Rechner r;
    for (const auto &f : faelle) {
        Eingabe e;
        e.teil1 = f.t1; e.doku = f.doku; e.praesentation = f.praes;
        e.schrift1 = f.s1; e.schrift2 = f.s2; e.wiso = f.wiso;
        Ergebnis erg = r.bewerte(e);
        CHECK_EQ(erg.werte.projekt, f.projekt);
        CHECK_EQ(erg.teil2, f.teil2);
        CHECK_EQ(erg.gesamt, f.gesamt);
        CHECK(erg.bestehen.bestanden() == f.bestanden);
    }

    // Fall mit zwei ungenügenden Bereichen: keine MEP kann retten
    {
        Eingabe e;
        e.teil1 = 29; e.doku = 77; e.praesentation = 67;
        e.schrift1 = 26; e.schrift2 = 15; e.wiso = 47;
        CHECK(!r.bewerte(e).mepMoeglich());
    }

    // Fall mit MEP in T23: 37 -> (2*37+83):3 = 52,33 -> 52.
    // Doku/Präsentation sind im Bogen nicht einzeln eingetragen, nur die Summe 7350.
    {
        Eingabe e;
        e.teil1 = 50; e.doku = 73; e.praesentation = 74;
        e.schrift1 = 39; e.schrift2 = 37; e.wiso = 60;
        Ergebnis ohne = r.bewerte(e);
        CHECK_EQ(ohne.werte.projekt, 74);       // 73,5 -> 74
        CHECK(!ohne.bestehen.bestanden());      // nur zwei Bereiche ausreichend
        CHECK(ohne.mepZulaessig[1]);
        e.mep = Mep::Schrift2;
        e.mepPunkte = 83;
        Ergebnis mit = r.bewerte(e);
        CHECK(mit.mepAngewendet);
        CHECK_EQ(mit.werte.schrift2, 52);
        CHECK(mit.bestehen.bestanden());
        // Der Bogen führt Teil 2 = 5060:80 = 63 und Gesamt = 61 – dort wurde die
        // Summe nach der MEP nicht nachgetragen (370 statt 520). Richtig ist:
        CHECK_EQ(mit.teil2, 65);                // 5210:80 = 65,125 -> 65
        CHECK_EQ(mit.gesamt, 62);               // 6210:100 = 62,1 -> 62
    }
}

// Stufendiagramm und Ergebnisfläche müssen zu Simulation und bewerte() passen
static void testStufenUndFlaeche()
{
    Rechner r;
    // Grenzfall C der Notiz: T1 48, Doku 50, T21b 48, T22 45, T23 52, WiSo 51
    Eingabe e;
    e.teil1 = 48; e.doku = 50; e.praesentation = 48;
    e.schrift1 = 45; e.schrift2 = 52; e.wiso = 51;
    const Flaeche f = r.flaeche(e, Mep::Schrift1);
    CHECK_EQ(f.mepAb[48], 62);
    CHECK(f.bei(48, 61).zone == Zone::MepReichtNicht);
    CHECK(f.bei(48, 62).zone == Zone::MitMep);
    // in T23 ist keine MEP möglich (52 ist schon ausreichend)
    const Flaeche f2 = r.flaeche(e, Mep::Schrift2);
    CHECK(f2.bei(48, 100).zone == Zone::MepUnzulaessig);

    // Grenzfall A: T1 65, Doku 70, T21b 68, T22 60, T23 58, WiSo 25 -> WiSo-MEP ab 39
    Eingabe a;
    a.teil1 = 65; a.doku = 70; a.praesentation = 68;
    a.schrift1 = 60; a.schrift2 = 58; a.wiso = 25;
    CHECK_EQ(r.flaeche(a, Mep::Wiso).mepAb[68], 39);

    // Exakte Werte: Projekt (50+48):2 = 49; Teil 2 aus gerundeten Bereichen
    const Exakt x = r.exakt(e, Mep::Schrift1, 62);
    CHECK(x.projekt == 49.0);
    CHECK(x.mepBereich > 50.66 && x.mepBereich < 50.67);   // (45*2+62):3 = 50,67

    // Vergleich mit bewerte() und simulierePraesentation über viele Eingaben
    unsigned zufall = 12345;
    auto naechste = [&zufall](int bis) { zufall = zufall * 1103515245u + 12345u; return int((zufall >> 8) % unsigned(bis + 1)); };
    for (int fall = 0; fall < 300; ++fall) {
        Eingabe z;
        z.teil1 = naechste(100); z.doku = 20 + naechste(80); z.praesentation = naechste(100);
        z.schrift1 = 20 + naechste(60); z.schrift2 = 20 + naechste(60); z.wiso = 20 + naechste(60);
        for (Mep mep : AlleMep) {
            const Flaeche fl = r.flaeche(z, mep);
            for (int p = 0; p <= 100; p += 7)
                for (int m = 0; m <= 100; m += 3) {
                    Eingabe b = z;
                    b.praesentation = p;
                    b.mep = mep;
                    b.mepPunkte = m;
                    const Ergebnis erg = r.bewerte(b);
                    const FlaechenPunkt &fp = fl.bei(p, m);
                    CHECK_EQ(fp.bestanden, erg.bestehen.bestanden());
                    CHECK_EQ(fp.gesamt, erg.gesamt);
                    CHECK_EQ(fp.teil2, erg.teil2);
                    CHECK_EQ(fp.zone == Zone::MitMep || fp.zone == Zone::MepReichtNicht, erg.mepAngewendet);
                }
        }
        const auto stufen = r.stufenPraesentation(z);
        const auto sim = r.simulierePraesentation(z);
        CHECK_EQ(stufen.size(), std::size_t(101));
        for (const SimZeile &zeile : sim) {
            const Stufe &st = stufen[std::size_t(zeile.ab)];
            CHECK_EQ(st.projekt, zeile.bereich);
            CHECK_EQ(st.teil2, zeile.teil2);
            CHECK_EQ(st.gesamt, zeile.gesamt);
            CHECK_EQ(st.bestanden, zeile.bestanden);
        }
        for (const Stufe &st : stufen) {
            CHECK_EQ(Rechner::runde(int(st.projektExakt * 2 + 0.25), 2), st.projekt);
            CHECK(st.teil2Exakt >= st.teil2 - 0.5 && st.teil2Exakt < st.teil2 + 0.5);
            CHECK(st.gesamtExakt >= st.gesamt - 0.5 && st.gesamtExakt < st.gesamt + 0.5);
        }
    }
}

int main()
{
    testNoten();
    testRunden();
    testBeispielBogen();
    testMepNichtZulaessigWennBestanden();
    testMepKannNichtRetten();
    testUngenuegendDurchMepBehebbar();
    testRegelwerke();
    testNiederschriften();
    testStufenUndFlaeche();
    TEST_ENDE();
}

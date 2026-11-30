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

int main()
{
    testNoten();
    testRunden();
    testBeispielBogen();
    testMepNichtZulaessigWennBestanden();
    testMepKannNichtRetten();
    testUngenuegendDurchMepBehebbar();
    testRegelwerke();
    TEST_ENDE();
}

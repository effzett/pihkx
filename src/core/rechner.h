// PIHKX – Rechenkern: Ergebnis, Bestehen, mündliche Ergänzungsprüfung, Simulation
//
// Reines C++17 ohne Qt, damit der Kern überall testbar ist.
//
// Rundung: Jede Zwischenstufe wird kaufmännisch auf ganze Punkte gerundet
// (Projektarbeit, Bereich mit MEP, Teil 2, Gesamt) – genau wie PIHK 3.x und
// das IHK-Ausgabeblatt. Gerechnet wird ganzzahlig, damit keine
// Gleitkomma-Effekte auftreten können.
#pragma once

#include "noten.h"
#include "regelwerk.h"

#include <vector>

namespace pihkx {

// Bereich, in dem eine mündliche Ergänzungsprüfung (MEP) stattfindet
enum class Mep { Keine = 0, Schrift1 = 1, Schrift2 = 2, Wiso = 3 };

constexpr Mep AlleMep[] = {Mep::Schrift1, Mep::Schrift2, Mep::Wiso};

// Eingaben aus dem Bewertungsbogen (alle Werte 0..100)
struct Eingabe {
    int teil1 = 0;
    int doku = 0;           // T21a
    int praesentation = 0;  // T21b (Präsentation + Fachgespräch)
    int schrift1 = 0;       // T22
    int schrift2 = 0;       // T23
    int wiso = 0;           // T24
    Mep mep = Mep::Keine;   // gewählter MEP-Bereich
    int mepPunkte = 0;      // Ergebnis der MEP
};

// Gewertete Punkte je Prüfungsbereich (Projekt aus Doku+Präsentation,
// schriftlicher Bereich ggf. mit MEP verrechnet)
struct Bereichswerte {
    int teil1 = 0;
    int projekt = 0;
    int schrift1 = 0;
    int schrift2 = 0;
    int wiso = 0;
};

// Bestehensregeln (FIAusbV § 16 Abs. 2 u. entsprechende)
struct Bestehen {
    bool gesamtAusreichend = false;        // Nr. 1: Gesamtergebnis >= ausreichend
    bool teil2Ausreichend = false;         // Nr. 2: Ergebnis Teil 2 >= ausreichend
    bool dreiBereicheAusreichend = false;  // Nr. 3: mind. 3 Bereiche von Teil 2 >= ausreichend
    bool keinUngenuegend = false;          // Nr. 4: kein Bereich von Teil 2 ungenügend
    bool bestanden() const
    {
        return gesamtAusreichend && teil2Ausreichend && dreiBereicheAusreichend && keinUngenuegend;
    }
};

struct Ergebnis {
    Bereichswerte werte;
    int teil2 = 0;
    int gesamt = 0;
    Bestehen bestehen;
    bool mepAngewendet = false;   // gewählte MEP ist zulässig und eingerechnet
    bool mepZulaessig[3] = {false, false, false};  // je Schrift1, Schrift2, Wiso
    bool mepMoeglich() const { return mepZulaessig[0] || mepZulaessig[1] || mepZulaessig[2]; }
};

// Eine Zeile der Simulation: ab dem Punktwert "ab" gilt dieser Stand
struct SimZeile {
    int ab = 0;
    int bereich = 0;   // gewertete Punkte des simulierten Bereichs (T21 bzw. Bereich mit MEP)
    int teil2 = 0;
    int gesamt = 0;
    bool bestanden = false;
    Note noteBereich() const { return noteAusPunkten(bereich); }
    Note noteTeil2() const { return noteAusPunkten(teil2); }
    Note noteGesamt() const { return noteAusPunkten(gesamt); }
};

// Ein Punkt des Stufendiagramms für Präsentation+Fachgespräch (T21b = 0..100):
// gewertete Punkte und die exakten (ungerundeten) Werte jeder Stufe
struct Stufe {
    int praesentation = 0;
    int projekt = 0;
    int teil2 = 0;
    int gesamt = 0;
    bool bestanden = false;
    double projektExakt = 0;
    double teil2Exakt = 0;
    double gesamtExakt = 0;
};

// Exakte Werte jeder Rechenstufe vor dem Runden. Jede Stufe rechnet – wie die
// Niederschrift – mit den gerundeten Werten der Stufe darunter.
struct Exakt {
    double projekt = 0;
    double mepBereich = 0;   // Bereich mit MEP (nur wenn mep != Keine)
    double teil2 = 0;
    double gesamt = 0;
};

// Ergebnisfläche Präsentation+Fachgespräch × MEP-Punkte für einen MEP-Bereich
enum class Zone {
    OhneMep,           // schon ohne MEP bestanden (MEP dann nicht zulässig)
    MitMep,            // MEP zulässig, mit diesen MEP-Punkten bestanden
    MepReichtNicht,    // MEP zulässig, diese MEP-Punkte reichen nicht
    AuchMitMepNicht,   // nicht bestanden, auch MEP 100 gäbe nicht den Ausschlag
    MepUnzulaessig     // Bereich ist schon ausreichend oder kein Bereich gewählt
};

struct FlaechenPunkt {
    Zone zone = Zone::MepUnzulaessig;
    int teil2 = 0;
    int gesamt = 0;
    bool bestanden = false;
};

struct Flaeche {
    static constexpr int N = 101;   // Punkte 0..100 je Achse
    Mep mep = Mep::Keine;
    std::vector<FlaechenPunkt> punkte;   // Index praesentation * N + mepPunkte
    int mepAb[N];                        // je T21b: erste MEP-Punktzahl mit Bestehen (-1: keine)
    int ohneMepAb = -1;                  // erster T21b-Wert, ab dem ohne MEP bestanden ist (-1: nie)
    const FlaechenPunkt &bei(int praesentation, int mepPunkte) const
    {
        return punkte[static_cast<std::size_t>(praesentation * N + mepPunkte)];
    }
};

class Rechner {
public:
    explicit Rechner(const Regelwerk &regeln = Regelwerk::standard());

    const Regelwerk &regeln() const { return m_regeln; }

    // kaufmännisch gerundeter Quotient für nichtnegative Werte
    static int runde(int zaehler, int nenner);

    int projekt(int doku, int praesentation) const;
    int mitMep(int schriftlich, int mepPunkte) const;
    int teil2(const Bereichswerte &w) const;
    int gesamt(const Bereichswerte &w) const;
    Bestehen pruefe(const Bereichswerte &w) const;

    // gewertete Bereiche; MEP wird eingerechnet, wenn mep != Keine (ohne Zulässigkeitsprüfung)
    Bereichswerte werte(const Eingabe &e, Mep mep, int mepPunkte) const;

    // Könnte die Prüfung bestanden werden, wenn im Bereich mep die MEP mit
    // 100 Punkten abgelegt würde? (mep == Keine: ohne MEP)
    bool koennteBestehen(const Eingabe &e, Mep mep) const;

    // MEP zulässig: Bereich schlechter als ausreichend, Prüfung ohne MEP nicht
    // bestanden und die MEP kann den Ausschlag für das Bestehen geben.
    bool mepZulaessig(const Eingabe &e, Mep mep) const;

    // Gesamtauswertung; die gewählte MEP wird nur eingerechnet, wenn sie zulässig ist.
    Ergebnis bewerte(const Eingabe &e) const;

    // Simulation Präsentation+Fachgespräch (T21b = 0..100) bei sonst gleichen
    // Eingaben (inkl. eingerechneter MEP). Eine Zeile bei 0 und bei jeder
    // Änderung einer Note oder des Bestehens.
    std::vector<SimZeile> simulierePraesentation(const Eingabe &e) const;

    // Simulation der MEP-Punkte (0..100) im Bereich mep. Leer, wenn die MEP
    // dort nicht zulässig ist.
    std::vector<SimZeile> simuliereMep(const Eingabe &e, Mep mep) const;

    // Alle 101 Stufen von T21b (gleiche Annahmen wie simulierePraesentation),
    // für das Stufendiagramm
    std::vector<Stufe> stufenPraesentation(const Eingabe &e) const;

    // Ergebnisfläche T21b (0..100) × MEP-Punkte (0..100) im Bereich mep. Die
    // Zulässigkeit der MEP wird für jeden T21b-Wert neu geprüft (wie bewerte()).
    Flaeche flaeche(const Eingabe &e, Mep mep) const;

    // exakte Werte jeder Stufe (mep != Keine: MEP mit mepPunkte eingerechnet)
    Exakt exakt(const Eingabe &e, Mep mep, int mepPunkte) const;

    // erster Punktwert, ab dem bestanden ist (-1: nie)
    static int bestandenAb(const std::vector<SimZeile> &zeilen);

    static int rohwert(const Eingabe &e, Mep mep);

private:
    template <typename F>
    std::vector<SimZeile> simuliere(F zeileFuer) const;

    Regelwerk m_regeln;
};

} // namespace pihkx

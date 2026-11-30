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

    // erster Punktwert, ab dem bestanden ist (-1: nie)
    static int bestandenAb(const std::vector<SimZeile> &zeilen);

    static int rohwert(const Eingabe &e, Mep mep);

private:
    template <typename F>
    std::vector<SimZeile> simuliere(F zeileFuer) const;

    Regelwerk m_regeln;
};

} // namespace pihkx

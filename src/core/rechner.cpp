#include "rechner.h"

namespace pihkx {

Rechner::Rechner(const Regelwerk &regeln) : m_regeln(regeln) {}

int Rechner::runde(int zaehler, int nenner)
{
    // round-half-up für nichtnegative Werte, exakt ganzzahlig
    return (2 * zaehler + nenner) / (2 * nenner);
}

int Rechner::projekt(int doku, int praesentation) const
{
    return runde(doku * m_regeln.gewichtDoku + praesentation * m_regeln.gewichtPraesentation,
                 m_regeln.gewichtDoku + m_regeln.gewichtPraesentation);
}

int Rechner::mitMep(int schriftlich, int mepPunkte) const
{
    return runde(schriftlich * m_regeln.mepGewichtSchriftlich + mepPunkte * m_regeln.mepGewichtMuendlich,
                 m_regeln.mepGewichtSchriftlich + m_regeln.mepGewichtMuendlich);
}

int Rechner::teil2(const Bereichswerte &w) const
{
    const int gP = m_regeln.info(Bereich::Projekt).gewicht;
    const int g1 = m_regeln.info(Bereich::Schrift1).gewicht;
    const int g2 = m_regeln.info(Bereich::Schrift2).gewicht;
    const int gW = m_regeln.info(Bereich::Wiso).gewicht;
    return runde(w.projekt * gP + w.schrift1 * g1 + w.schrift2 * g2 + w.wiso * gW, gP + g1 + g2 + gW);
}

int Rechner::gesamt(const Bereichswerte &w) const
{
    const int gT = m_regeln.info(Bereich::Teil1).gewicht;
    const int gP = m_regeln.info(Bereich::Projekt).gewicht;
    const int g1 = m_regeln.info(Bereich::Schrift1).gewicht;
    const int g2 = m_regeln.info(Bereich::Schrift2).gewicht;
    const int gW = m_regeln.info(Bereich::Wiso).gewicht;
    return runde(w.teil1 * gT + w.projekt * gP + w.schrift1 * g1 + w.schrift2 * g2 + w.wiso * gW,
                 gT + gP + g1 + g2 + gW);
}

Bestehen Rechner::pruefe(const Bereichswerte &w) const
{
    Bestehen b;
    const int t2[4] = {w.projekt, w.schrift1, w.schrift2, w.wiso};
    int ausreichend = 0;
    bool ungenuegend = false;
    for (int p : t2) {
        if (istAusreichend(p))
            ++ausreichend;
        if (istUngenuegend(p))
            ungenuegend = true;
    }
    b.gesamtAusreichend = istAusreichend(gesamt(w));
    b.teil2Ausreichend = istAusreichend(teil2(w));
    b.dreiBereicheAusreichend = ausreichend >= 3;
    b.keinUngenuegend = !ungenuegend;
    return b;
}

int Rechner::rohwert(const Eingabe &e, Mep mep)
{
    switch (mep) {
    case Mep::Schrift1: return e.schrift1;
    case Mep::Schrift2: return e.schrift2;
    case Mep::Wiso:     return e.wiso;
    case Mep::Keine:    break;
    }
    return 0;
}

Bereichswerte Rechner::werte(const Eingabe &e, Mep mep, int mepPunkte) const
{
    Bereichswerte w;
    w.teil1 = e.teil1;
    w.projekt = projekt(e.doku, e.praesentation);
    w.schrift1 = e.schrift1;
    w.schrift2 = e.schrift2;
    w.wiso = e.wiso;
    switch (mep) {
    case Mep::Schrift1: w.schrift1 = mitMep(e.schrift1, mepPunkte); break;
    case Mep::Schrift2: w.schrift2 = mitMep(e.schrift2, mepPunkte); break;
    case Mep::Wiso:     w.wiso = mitMep(e.wiso, mepPunkte); break;
    case Mep::Keine:    break;
    }
    return w;
}

bool Rechner::koennteBestehen(const Eingabe &e, Mep mep) const
{
    return pruefe(werte(e, mep, 100)).bestanden();
}

bool Rechner::mepZulaessig(const Eingabe &e, Mep mep) const
{
    if (mep == Mep::Keine)
        return false;
    if (istAusreichend(rohwert(e, mep)))      // nur bei "schlechter als ausreichend"
        return false;
    if (koennteBestehen(e, Mep::Keine))        // schon bestanden: kein Ausschlag möglich
        return false;
    return koennteBestehen(e, mep);            // MEP kann den Ausschlag geben
}

Ergebnis Rechner::bewerte(const Eingabe &e) const
{
    Ergebnis r;
    for (int i = 0; i < 3; ++i)
        r.mepZulaessig[i] = mepZulaessig(e, AlleMep[i]);
    r.mepAngewendet = e.mep != Mep::Keine && mepZulaessig(e, e.mep);
    r.werte = werte(e, r.mepAngewendet ? e.mep : Mep::Keine, e.mepPunkte);
    r.teil2 = teil2(r.werte);
    r.gesamt = gesamt(r.werte);
    r.bestehen = pruefe(r.werte);
    return r;
}

template <typename F>
std::vector<SimZeile> Rechner::simuliere(F zeileFuer) const
{
    std::vector<SimZeile> zeilen;
    for (int i = 0; i <= 100; ++i) {
        SimZeile z = zeileFuer(i);
        z.ab = i;
        if (zeilen.empty()) {
            zeilen.push_back(z);
            continue;
        }
        const SimZeile &v = zeilen.back();
        if (z.noteBereich() != v.noteBereich() || z.noteTeil2() != v.noteTeil2()
            || z.noteGesamt() != v.noteGesamt() || z.bestanden != v.bestanden)
            zeilen.push_back(z);
    }
    return zeilen;
}

std::vector<SimZeile> Rechner::simulierePraesentation(const Eingabe &e) const
{
    const Ergebnis basis = bewerte(e);
    const Mep mep = basis.mepAngewendet ? e.mep : Mep::Keine;
    return simuliere([&](int i) {
        Eingabe s = e;
        s.praesentation = i;
        const Bereichswerte w = werte(s, mep, e.mepPunkte);
        SimZeile z;
        z.bereich = w.projekt;
        z.teil2 = teil2(w);
        z.gesamt = gesamt(w);
        z.bestanden = pruefe(w).bestanden();
        return z;
    });
}

std::vector<SimZeile> Rechner::simuliereMep(const Eingabe &e, Mep mep) const
{
    if (!mepZulaessig(e, mep))
        return {};
    return simuliere([&](int i) {
        const Bereichswerte w = werte(e, mep, i);
        SimZeile z;
        switch (mep) {
        case Mep::Schrift1: z.bereich = w.schrift1; break;
        case Mep::Schrift2: z.bereich = w.schrift2; break;
        case Mep::Wiso:     z.bereich = w.wiso; break;
        case Mep::Keine:    break;
        }
        z.teil2 = teil2(w);
        z.gesamt = gesamt(w);
        z.bestanden = pruefe(w).bestanden();
        return z;
    });
}

int Rechner::bestandenAb(const std::vector<SimZeile> &zeilen)
{
    for (const auto &z : zeilen)
        if (z.bestanden)
            return z.ab;
    return -1;
}

} // namespace pihkx

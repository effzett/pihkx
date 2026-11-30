// Vergleich des neuen Rechenkerns mit der Rechenlogik von PIHK 3.6.0
//
// Geprüft werden für jede Eingabe: gewertete Bereiche, Teil 2, Gesamt,
// Bestehen, MEP-Zulässigkeit je Bereich und beide Simulationslisten.
//
// Einzige gewollte Abweichung: PIHKX zeigt in den Simulationen immer eine
// Zeile für 0 Punkte. PIHK 3 hat sie weggelassen, wenn bei 0 alle drei
// Noten "ungenügend" und die Prüfung nicht bestanden war.
//
// Abgedeckt (Standard / mit Umgebungsvariable PIHKX_VOLL=1):
//   1. alle Kombinationen im Raster 10 / 5 Punkte (1,77 Mio. / 85,8 Mio.)
//      für Ergebnis, Bestehen und MEP-Zulässigkeit
//   2. alle Kombinationen im Raster 20 / 10 Punkte mit jeder MEP-Wahl und
//      MEP-Punkten in 10er-Schritten, inkl. beider Simulationen
//   3. 200 000 / 2 Mio. Zufallsfälle (feste Saat), gehäuft um die
//      Notengrenzen, inkl. beider Simulationen

#include "legacy/legacy_pihk3.h"
#include "mini_test.h"
#include "rechner.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <random>
#include <sstream>

using namespace pihkx;

namespace {

long long g_faelle = 0;
int g_gemeldet = 0;

std::string beschreibe(const legacy::Zustand &z)
{
    std::ostringstream s;
    s << "T1=" << z.ga0 << " Doku=" << z.doku << " Praes=" << z.prfg << " T22=" << z.ga1
      << " T23=" << z.ga2 << " WISO=" << z.wiso << " Radio=" << z.radio << " MEP=" << z.mepPunkte;
    return s.str();
}

void melde(const legacy::Zustand &z, const char *was)
{
    ++minitest::fehler();
    if (g_gemeldet++ < 30)
        std::fprintf(stderr, "Abweichung (%s) bei %s\n", was, beschreibe(z).c_str());
}

bool gleicheSim(const std::vector<legacy::SimEintrag> &alt, const std::vector<SimZeile> &neu)
{
    size_t start = 0;
    if (!neu.empty() && (alt.empty() || alt.front().i != 0)) {
        // gewollte Abweichung: neue Zeile bei 0
        start = 1;
    }
    if (neu.size() - start != alt.size())
        return false;
    for (size_t k = 0; k < alt.size(); ++k) {
        const SimZeile &n = neu[k + start];
        const legacy::SimEintrag &a = alt[k];
        if (n.ab != a.i || notenText(n.noteBereich()) != a.a || notenText(n.noteTeil2()) != a.b
            || notenText(n.noteGesamt()) != a.g || n.bestanden != a.passed)
            return false;
    }
    return true;
}

void vergleiche(const Rechner &r, const legacy::Zustand &z, bool mitSimulation)
{
    ++g_faelle;
    ++minitest::pruefungen();

    Eingabe e;
    e.teil1 = z.ga0; e.doku = z.doku; e.praesentation = z.prfg;
    e.schrift1 = z.ga1; e.schrift2 = z.ga2; e.wiso = z.wiso;
    e.mep = static_cast<Mep>(z.radio);
    e.mepPunkte = z.mepPunkte;

    const legacy::Ergebnis alt = legacy::auswerten(z, mitSimulation);
    const Ergebnis neu = r.bewerte(e);

    if (neu.werte.projekt != alt.t21 || neu.werte.schrift1 != alt.t22 || neu.werte.schrift2 != alt.t23
        || neu.werte.wiso != alt.t24) {
        melde(z, "Bereichswerte");
        return;
    }
    if (neu.teil2 != alt.t2) { melde(z, "Teil 2"); return; }
    if (neu.gesamt != alt.all) { melde(z, "Gesamt"); return; }
    if (neu.bestehen.bestanden() != (alt.status == 0)) { melde(z, "Bestehen"); return; }
    if (neu.bestehen.keinUngenuegend != ((alt.status & 1) == 0)
        || neu.bestehen.dreiBereicheAusreichend != ((alt.status & 2) == 0)
        || neu.bestehen.teil2Ausreichend != ((alt.status & 4) == 0)
        || neu.bestehen.gesamtAusreichend != ((alt.status & 8) == 0)) {
        melde(z, "Bestehensregeln");
        return;
    }
    if (neu.mepMoeglich() != alt.mAllowed) { melde(z, "MEP moeglich"); return; }
    for (int k = 0; k < 3; ++k) {
        if (neu.mepZulaessig[k] != alt.radioEnabled[k + 1]) { melde(z, "MEP zulaessig"); return; }
    }
    if (neu.mepAngewendet != (alt.nr != 0)) { melde(z, "MEP angewendet"); return; }

    if (!mitSimulation)
        return;

    if (!gleicheSim(alt.prfg, r.simulierePraesentation(e))) { melde(z, "Simulation Praesentation"); return; }
    const Mep wahl = neu.mepAngewendet ? e.mep : Mep::Keine;
    const auto neuMep = (wahl == Mep::Keine) ? std::vector<SimZeile>{} : r.simuliereMep(e, wahl);
    if (!gleicheSim(alt.mepr, neuMep)) { melde(z, "Simulation MEP"); return; }
}

} // namespace

int main()
{
    const bool voll = std::getenv("PIHKX_VOLL") != nullptr;
    const Rechner r;

    // 1. Raster ohne Simulation
    {
        const int schritt = voll ? 5 : 10;
        for (int t1 = 0; t1 <= 100; t1 += schritt)
        for (int doku = 0; doku <= 100; doku += schritt)
        for (int praes = 0; praes <= 100; praes += schritt)
        for (int a = 0; a <= 100; a += schritt)
        for (int b = 0; b <= 100; b += schritt)
        for (int w = 0; w <= 100; w += schritt) {
            legacy::Zustand z;
            z.ga0 = t1; z.doku = doku; z.prfg = praes; z.ga1 = a; z.ga2 = b; z.wiso = w;
            vergleiche(r, z, false);
        }
        std::printf("Raster %d: %lld Faelle\n", schritt, g_faelle);
    }

    // 2. Raster mit MEP-Wahl und Simulation
    {
        const long long vorher = g_faelle;
        const int schritt = voll ? 10 : 20;
        for (int t1 = 0; t1 <= 100; t1 += schritt)
        for (int doku = 0; doku <= 100; doku += schritt)
        for (int praes = 0; praes <= 100; praes += schritt)
        for (int a = 0; a <= 100; a += schritt)
        for (int b = 0; b <= 100; b += schritt)
        for (int w = 0; w <= 100; w += schritt) {
            legacy::Zustand z;
            z.ga0 = t1; z.doku = doku; z.prfg = praes; z.ga1 = a; z.ga2 = b; z.wiso = w;
            vergleiche(r, z, true);
            for (int radio = 1; radio <= 3; ++radio) {
                const int roh = radio == 1 ? a : radio == 2 ? b : w;
                if (roh >= 50)
                    continue;
                for (int mep = 0; mep <= 100; mep += 10) {
                    z.radio = radio;
                    z.mepPunkte = mep;
                    vergleiche(r, z, true);
                }
            }
        }
        std::printf("Raster %d mit Simulation: %lld Faelle\n", schritt, g_faelle - vorher);
    }

    // 3. Zufallsfälle um die Grenzen
    {
        const long long vorher = g_faelle;
        std::mt19937 gen(20261130u);
        std::uniform_int_distribution<int> beliebig(0, 100);
        std::uniform_int_distribution<int> grenz(20, 70);
        std::uniform_int_distribution<int> wahl(0, 3);
        const long anzahl = voll ? 2000000 : 200000;
        auto wert = [&]() { return (gen() & 1) ? grenz(gen) : beliebig(gen); };
        for (long n = 0; n < anzahl; ++n) {
            legacy::Zustand z;
            z.ga0 = wert(); z.doku = wert(); z.prfg = wert();
            z.ga1 = wert(); z.ga2 = wert(); z.wiso = wert();
            z.radio = wahl(gen);
            z.mepPunkte = beliebig(gen);
            vergleiche(r, z, true);
        }
        std::printf("Zufall: %lld Faelle\n", g_faelle - vorher);
    }

    TEST_ENDE();
}

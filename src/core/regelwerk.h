// PIHKX – Regelwerk je Beruf/Fachrichtung
//
// Quelle: Fachinformatikerausbildungsverordnung (FIAusbV) vom 28.02.2020,
// Gewichtung §§ 16, 24, 32, 40; mündliche Ergänzungsprüfung §§ 17, 25, 33, 41.
// Alle vier Fachrichtungen haben dieselbe Struktur:
//   Teil 1 (20 %), betriebliche Projektarbeit (50 %, Dokumentation und
//   Präsentation/Fachgespräch je 50 %), zwei schriftliche Bereiche (je 10 %),
//   Wirtschafts- und Sozialkunde (10 %).
//   Mündliche Ergänzungsprüfung (MEP) nur in einem der drei schriftlichen
//   Bereiche von Teil 2, Gewichtung bisheriges Ergebnis : MEP = 2 : 1.
#pragma once

#include <string>
#include <vector>

namespace pihkx {

// Prüfungsbereiche in der Reihenfolge des Bewertungsbogens
enum class Bereich {
    Teil1 = 0,   // Einrichten eines IT-gestützten Arbeitsplatzes
    Projekt,     // betriebliche Projektarbeit (T21)
    Schrift1,    // 1. schriftlicher Bereich von Teil 2 (T22)
    Schrift2,    // 2. schriftlicher Bereich von Teil 2 (T23)
    Wiso         // Wirtschafts- und Sozialkunde (T24)
};

constexpr int AnzahlBereiche = 5;

struct BereichInfo {
    std::string kurz;   // z. B. "T22"
    std::string name;   // Name laut Verordnung
    int gewicht;        // Prozent am Gesamtergebnis
};

struct Regelwerk {
    std::string id;            // stabiler Schlüssel, z. B. "FIAE-2020"
    std::string beruf;         // "Fachinformatiker/-in"
    std::string fachrichtung;  // "Anwendungsentwicklung"
    std::string quelle;        // "FIAusbV 2020, §§ 16, 17"
    BereichInfo bereiche[AnzahlBereiche];
    // Gewichte innerhalb der Projektarbeit (Dokumentation : Präsentation+Fachgespräch)
    int gewichtDoku = 50;
    int gewichtPraesentation = 50;
    // MEP: bisheriges Ergebnis : MEP
    int mepGewichtSchriftlich = 2;
    int mepGewichtMuendlich = 1;

    const BereichInfo &info(Bereich b) const { return bereiche[static_cast<int>(b)]; }

    static const std::vector<Regelwerk> &alle();
    static const Regelwerk *finde(const std::string &id);
    static const char *const StandardId;   // Voreinstellung: "FISI-2020"
    static const Regelwerk &standard();     // Systemintegration
};

} // namespace pihkx

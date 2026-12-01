// PIHKX – Ausgabeblatt eines Prüflings als HTML (für QTextDocument / PDF)
//
// Zwei Varianten:
//  - Niederschrift: Rechenweg Zeile für Zeile wie im Formular der IHK
//    (Punkte × Faktor = Ergebnis, Summen, Teilungen), zum Abgleich mit dem
//    amtlichen Bogen. Ausdrücklich kein amtliches Dokument.
//  - Übersicht: Ergebnis, Bereiche mit Noten, Bestehensregeln, Rechenweg mit
//    ungerundeten Zwischenwerten, MEP und Simulation, Prüfer und Rollen.
//
// Das HTML hält sich an die Teilmenge, die QTextDocument darstellen kann.
#pragma once

#include "einstellungen.h"
#include "pruefling.h"

#include <QString>

namespace pihkx {

enum class AusgabeblattArt { Niederschrift, Uebersicht };

// schriftPt: Grundschriftgröße; Überschriften werden relativ dazu gesetzt
QString ausgabeblattHtml(AusgabeblattArt art, const Pruefling &p, const QString &programmVersion,
                         double schriftPt = 8.5);

// Vorschlag für den PDF-Dateinamen, z. B. "Max_Mustermann_20261124_123_Niederschrift.pdf"
QString ausgabeblattDateiname(AusgabeblattArt art, const Pruefling &p,
                               const Dateinamensmuster &muster = Dateinamensmuster());

} // namespace pihkx

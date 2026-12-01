// PIHKX – Ausgabeblatt als PDF schreiben (eine A4-Seite, Schrift wird bei Bedarf verkleinert)
#pragma once

#include "ausgabeblatt.h"
#include "bericht.h"

#include <QString>

namespace pihkx {

// Schreibt das Ausgabeblatt nach pfad. Liefert die Seitenzahl (0 bei Fehler);
// schriftPt erhält die verwendete Grundschriftgröße.
int schreibeAusgabeblattPdf(AusgabeblattArt art, const Pruefling &p, const QString &programmVersion,
                            const QString &pfad, double *schriftPt = nullptr);

// Bericht über einen Ordner, A4 quer, mehrseitig mit Seitenzahlen. Liefert die Seitenzahl (0 bei Fehler).
int schreibeBerichtPdf(const BerichtDaten &daten, const QString &programmVersion, const QString &pfad);

} // namespace pihkx

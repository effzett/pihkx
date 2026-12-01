// PIHKX – Ausgabeblatt als PDF schreiben (eine A4-Seite, Schrift wird bei Bedarf verkleinert)
#pragma once

#include "ausgabeblatt.h"

#include <QString>

namespace pihkx {

// Schreibt das Ausgabeblatt nach pfad. Liefert die Seitenzahl (0 bei Fehler);
// schriftPt erhält die verwendete Grundschriftgröße.
int schreibeAusgabeblattPdf(AusgabeblattArt art, const Pruefling &p, const QString &programmVersion,
                            const QString &pfad, double *schriftPt = nullptr);

} // namespace pihkx

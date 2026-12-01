// PIHKX – Bericht über alle Prüflinge eines Ordners (z. B. eines Prüfungstags)
//
// Liest alle Prüflingsdateien (*.json) eines Ordners, berechnet die Ergebnisse
// neu und erzeugt daraus eine Übersicht als HTML (für QTextDocument / PDF,
// A4 quer): eine Zeile je Prüfling mit Punkten, Ergebnis und Korrektoren,
// darunter eine Zusammenfassung mit Notenspiegel. Dateien, die keine gültige
// Prüflingsdatei sind, werden mit Grund aufgeführt.
#pragma once

#include "pruefling.h"

#include <QList>
#include <QString>

namespace pihkx {

struct BerichtEintrag {
    QString datei;      // Dateiname ohne Pfad
    Pruefling pruefling;
    Ergebnis ergebnis;
};

struct BerichtUebersprungen {
    QString datei;
    QString grund;
};

struct BerichtDaten {
    QString ordner;
    QList<BerichtEintrag> eintraege;            // sortiert nach Datum, dann Name
    QList<BerichtUebersprungen> uebersprungen;
};

BerichtDaten ladeBerichtsordner(const QString &ordner);

QString berichtHtml(const BerichtDaten &daten, const QString &programmVersion);

// Vorschlag für den PDF-Namen, z. B. "Bericht_20260129.pdf" (Datum des ersten Prüflings)
QString berichtDateiname(const BerichtDaten &daten);

} // namespace pihkx

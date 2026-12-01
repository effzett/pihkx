// Hilfsfunktionen: JSON-Datei lesen/schreiben mit klaren Fehlermeldungen
#pragma once

#include <QJsonObject>
#include <QString>

namespace pihkx {

// liest ein JSON-Objekt; false + Meldung bei fehlender/unlesbarer/kaputter Datei
bool leseJsonDatei(const QString &pfad, QJsonObject &ziel, QString *fehler);
// schreibt atomar (QSaveFile), legt den Ordner bei Bedarf an
bool schreibeJsonDatei(const QString &pfad, const QJsonObject &o, QString *fehler);

} // namespace pihkx

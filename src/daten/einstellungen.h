// PIHKX – Einstellungen (in QSettings gespeichert)
//
// Dateinamensmuster wie in PIHK: bis zu drei Bestandteile (Name, Datum,
// Prüflingsnummer) in frei wählbarer Reihenfolge, ein Trennzeichen zwischen den
// Bestandteilen und ein Ersatz für Leerzeichen im Namen. Zeichen, die unter
// Windows oder macOS in Dateinamen nicht erlaubt sind, werden entfernt.
#pragma once

#include <QList>
#include <QString>
#include <QStandardPaths>

class QSettings;

namespace pihkx {

struct Pruefling;

struct Dateinamensmuster {
    enum class Teil { Leer, Name, Datum, Nummer };
    enum class Datumsformat { JJJJMMTT, JJJJ_MM_TT, TTMMJJJJ };

    Teil teile[3] = {Teil::Name, Teil::Datum, Teil::Nummer};
    QString trenner = QStringLiteral("_");          // zwischen den Bestandteilen
    QString leerzeichen = QStringLiteral("_");      // Ersatz für Leerzeichen im Namen ("" = entfernen)
    Datumsformat datumsformat = Datumsformat::JJJJMMTT;

    // Dateiname mit Endung ".json"; leere Bestandteile entfallen samt Trenner
    QString dateiname(const Pruefling &p) const;

    bool operator==(const Dateinamensmuster &o) const;
};

struct Einstellungen {
    // Fachrichtung beim Programmstart: leer = zuletzt verwendete
    QString startRegelwerk;
    Dateinamensmuster dateinamen;
    // Sollzeit der Zeitmessung (Präsentation; bei Bedarf Präsentation + Fachgespräch)
    int sollzeitMinuten = 15;
    // Ansicht des Hauptfensters: "standard", "tabelle"
    QString ansicht = QStringLiteral("standard");
    // Arbeitsordner für Öffnen, Speichern, Ausgabeblatt und Bericht (leer = Dokumente)
    QString arbeitsordner;
    // Ordner einer anderswo geöffneten oder gespeicherten Datei als neuen Arbeitsordner übernehmen
    bool ordnerMerken = true;

    // Arbeitsordner oder, wenn leer, der Dokumente-Ordner
    QString ordner() const;

    static Einstellungen laden(QSettings &s);
    void speichern(QSettings &s) const;
};

} // namespace pihkx

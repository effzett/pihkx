// PIHKX – Prüflingsdatei (eine JSON-Datei je Prüfling)
//
// Enthält nur Eingaben, keine Ergebnisse: die werden beim Laden immer neu
// berechnet. Prüfer stehen mit ID und Namen drin, damit die Datei auch ohne
// Prüferliste lesbar bleibt; Telefonnummern u. ä. werden nicht übernommen.
#pragma once

#include "rechner.h"

#include <QDate>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace pihkx {

struct PrueferEintrag {
    QString id;
    QString name;
    bool k1 = false;        // Erstkorrektur
    bool k2 = false;        // Zweitkorrektur
    bool anwesend = false;
};

struct Pruefling {
    static constexpr int FormatVersion = 1;

    QString regelwerk = QString::fromLatin1(Regelwerk::StandardId);
    // MEP geplant, Punkte noch offen: Bereich steht in punkte.mep, wird aber nicht eingerechnet
    bool mepOffen = false;
    QString name;
    QString nummer;
    QDate datum;
    Eingabe punkte;
    QString ausschussId;
    QString ausschussName;
    QList<PrueferEintrag> pruefer;
    int pruefungszeitSekunden = 0;
    // Wiederholungsprüfung: Bereiche, deren Ergebnis aus einer früheren Prüfung
    // übernommen wird (Spalte „B“ der IHK-Niederschrift). Am Rechnen ändert das nichts.
    bool wiederholung = false;
    bool uebernommen[AnzahlBereiche] = {false, false, false, false, false};
    // Eingabe für die Berechnung: eine geplante MEP ohne Punkte zählt noch nicht
    Eingabe rechenEingabe() const
    {
        Eingabe e = punkte;
        if (mepOffen)
            e.mep = Mep::Keine;
        return e;
    }
    bool istUebernommen(Bereich b) const { return wiederholung && uebernommen[static_cast<int>(b)]; }

    QJsonObject toJson(const QString &programmVersion) const;
    static bool fromJson(const QJsonObject &o, Pruefling &ziel, QString *fehler);

    bool speichern(const QString &pfad, const QString &programmVersion, QString *fehler) const;
    static bool laden(const QString &pfad, Pruefling &ziel, QString *fehler);

    // Vorschlag für den Dateinamen mit dem Standardmuster, z. B.
    // "Max_Mustermann_20261124_123456789.json" (eigenes Muster: Dateinamensmuster)
    QString dateinamenVorschlag() const;
};

// Prüfung der Rollen im Prüfungsausschuss
struct BesetzungsBefund {
    QStringList fehler;     // z. B. kein oder mehrere Erstkorrektoren
    QStringList hinweise;   // z. B. Korrektor nicht als anwesend markiert
    bool inOrdnung() const { return fehler.isEmpty() && hinweise.isEmpty(); }
};

BesetzungsBefund pruefeBesetzung(const QList<PrueferEintrag> &pruefer);

} // namespace pihkx

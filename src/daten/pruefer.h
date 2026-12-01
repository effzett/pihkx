// PIHKX – Prüferliste (Stammdaten): Prüfer und Prüfungsausschüsse
//
// Gespeichert als JSON-Datei im Datenordner von PIHKX (nie im Repo).
// Prüfer und Ausschüsse haben feste IDs; Ausschüsse verweisen per ID auf
// Prüfer, ein Prüfer kann in mehreren Ausschüssen sein. Die Reihenfolge der
// Listen bleibt so, wie sie angelegt wurde.
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

namespace pihkx {

enum class Gruppe { Keine = 0, Arbeitgeber, Arbeitnehmer, Lehrkraft };

QString gruppeText(Gruppe g);          // Anzeige, z. B. "Arbeitgeber"
QString gruppeSchluessel(Gruppe g);    // in der Datei, z. B. "arbeitgeber"
Gruppe gruppeAusSchluessel(const QString &s);

struct Pruefer {
    QString id;
    QString name;
    Gruppe gruppe = Gruppe::Keine;
    QString telefonFirma;
    QString telefonPrivat;
    QString email;
    QString bemerkung;
};

struct Ausschuss {
    QString id;
    QString name;
    QString regelwerk;       // Regelwerk-ID, z. B. "FIAE-2020"
    QStringList mitglieder;  // Prüfer-IDs in Anzeigereihenfolge
};

class PrueferListe {
public:
    static constexpr int FormatVersion = 1;
    static QString standardPfad();   // <AppData>/pruefer.json
    static QString neueId();

    QList<Pruefer> pruefer;
    QList<Ausschuss> ausschuesse;

    // Fehlt die Datei, ist das kein Fehler: die Liste bleibt leer.
    bool laden(const QString &pfad, QString *fehler);
    // Schreibt atomar (erst vollständig, dann ersetzen).
    bool speichern(const QString &pfad, QString *fehler) const;

    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &o, PrueferListe &ziel, QString *fehler);

    const Pruefer *findePruefer(const QString &id) const;
    Pruefer *findePruefer(const QString &id);
    const Ausschuss *findeAusschuss(const QString &id) const;
    Ausschuss *findeAusschuss(const QString &id);
    QList<const Ausschuss *> ausschuesseFuer(const QString &regelwerk) const;
    QStringList ausschuesseMitPruefer(const QString &prueferId) const;  // Namen

    Pruefer &neuerPruefer(const QString &name);
    Ausschuss &neuerAusschuss(const QString &name, const QString &regelwerk);
    // entfernt den Prüfer auch aus allen Ausschüssen
    void entfernePruefer(const QString &id);
    void entferneAusschuss(const QString &id);
};

} // namespace pihkx

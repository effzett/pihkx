// PIHKX – Grundlage aller Ansichten des Hauptfensters
//
// Eine Ansicht zeigt die Sitzung (den aktuellen Prüfling) und ändert sie über
// deren Setter. Menüs, Dateien und Dialoge gehören zum Hauptfenster.
#pragma once

#include "sitzung.h"

#include <QColor>
#include <QString>
#include <QWidget>

class QTableWidget;

class Ansicht : public QWidget {
    Q_OBJECT
public:
    Ansicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr) : QWidget(parent), m_sitzung(sitzung) {}

    // Befehle, die das Hauptfenster ausführt (für Ansichten mit eigenen Knöpfen)
    enum class Befehl { Neu, NeuMitAnwesenheit, Oeffnen, Speichern, Ausgabeblatt, Arbeitsordner };

    // Fokus auf das Namensfeld (nach „Neuer Prüfling“)
    virtual void fokusAufName() {}
    // aktuelle Datei (leer = noch nicht gespeichert) und Arbeitsordner, für Ansichten, die sie zeigen
    virtual void zeigeDatei(const QString &pfad, const QString &arbeitsordner)
    {
        Q_UNUSED(pfad)
        Q_UNUSED(arbeitsordner)
    }

signals:
    void prueferVerwaltenGewuenscht();
    void befehlGewuenscht(Ansicht::Befehl befehl);

protected:
    pihkx::Sitzung *m_sitzung;
};

// ---- gemeinsame Hilfen für die Ansichten
namespace ansicht {

inline const char *const Gruen = "#1f9d55";
inline const char *const Rot = "#d63b3b";
inline const char *const Orange = "#d98a00";

// Farben passend zur aktuellen Palette (hell/dunkel). Stilvorlagen mit Platzhaltern:
// %G% gedämpfte Schrift, %R% Rahmen, %D% abgeschaltet, %FL% leichte Fläche,
// %OK% / %NOK% grün/rot getönte Fläche, %AK% Akzent (Dunkelblau, im Dunkeln hell). setzeStil merkt die Vorlage am Widget;
// wendeStileAn setzt sie (z. B. nach einem Wechsel Hell/Dunkel) für alle Kinder neu ein.
QColor mische(const QColor &a, const QColor &b, double anteilA);
void setzeStil(QWidget *w, const QString &vorlage);
void wendeStilAn(QWidget *w);
void wendeStileAn(QWidget *wurzel);
// Stil einer Note als „Plakette“ (heller Grund, dunkle Schrift: hell und dunkel lesbar)
QString plakette(int punkte);

// Farbe einer Punktzahl: rot ungenügend, orange mangelhaft, sonst grün
const char *farbe(int punkte);
QString notenWort(int punkte);
// "<b>53</b> ausreichend" in der passenden Farbe
QString punkteText(int punkte);
// "✓ text" / "✗ text" grün/rot
QString regelText(bool ok, const QString &text);
// HTML-Zeilen der Ausschussprüfung (Fehler, Hinweise oder „in Ordnung“)
QString besetzungsText(const pihkx::BesetzungsBefund &b, bool leer);

// Simulationstabelle mit Spalten ab | Bereich | Teil 2 | Gesamt | Status.
// Zeile 0 trägt den Punktwert in Qt::UserRole (für Klick → übernehmen).
// aktuell >= 0: Zeile, in deren Bereich der aktuelle Wert liegt, wird markiert.
void fuelleSimulation(QTableWidget *tabelle, const std::vector<pihkx::SimZeile> &zeilen, const QString &bereichKurz,
                      int aktuell = -1);

// Tabelle für Simulationen anlegen (nicht editierbar, ohne Zeilenköpfe)
QTableWidget *neueSimulationstabelle(QWidget *parent);

// Prüfertabelle (Prüfer | K1 | K2 | anwesend) anlegen
QTableWidget *neuePrueferTabelle(QWidget *parent);
// Zeilen mit Ankreuzfeldern neu aufbauen; Häkchen ändern die Rollen in der Sitzung
void baueRollen(QTableWidget *tabelle, pihkx::Sitzung *sitzung);
// Ausschuss wählen; verwirft der Wechsel Rollen aus der Datei, vorher nachfragen.
// false = abgebrochen (Auswahlfeld dann mit baueAusschuss() zurücksetzen)
bool waehleAusschuss(QWidget *eltern, pihkx::Sitzung *sitzung, const QString &id);
// Häkchen an die Sitzung angleichen, ohne die Tabelle neu aufzubauen
void setzeRollen(QTableWidget *tabelle, const QList<pihkx::PrueferEintrag> &pruefer);

} // namespace ansicht

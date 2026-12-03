// PIHKX – Hauptfenster
//
// Menüs, Dateien, Dialoge und Einstellungen. Der Zustand des aktuellen Prüflings
// liegt in der Sitzung; angezeigt wird er von einer der Ansichten (Standard,
// Tabellenblatt, …), zwischen denen das Menü „Ansicht“ umschaltet.
#pragma once

#include "einstellungen.h"
#include "pruefer.h"
#include "sitzung.h"

#include <QMainWindow>
#include <QMap>

class Ansicht;
class SimulationsFenster;
class QAction;
class QStackedWidget;

class Hauptfenster : public QMainWindow {
    Q_OBJECT
public:
    explicit Hauptfenster(QWidget *parent = nullptr);

    // für Tests/Bildschirmfotos
    void setzePrueferListenPfad(const QString &pfad);
    bool oeffneDatei(const QString &pfad);
    void waehleAnsicht(const QString &id);
    QString aktuelleAnsicht() const;
    SimulationsFenster *simulationsFenster() const { return m_simFenster; }
    pihkx::Sitzung *sitzung() const { return m_sitzung; }

    // (Kennung, Menütext) aller Ansichten
    static QList<QPair<QString, QString>> ansichten();

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void baueMenue();

    // Prüferliste
    void ladePrueferListe();
    bool speicherePrueferListe();
    void prueferVerwalten();

    // Prüflingsdatei
    void neu(bool auchAnwesenheit = false);
    void merkeOrdner(const QString &dateiPfad);
    void waehleArbeitsordner();
    void oeffnen();
    bool speichern();
    bool speichernUnter();
    bool schreibe(const QString &pfad);
    bool frageSpeichern();
    void aktualisiereTitel();

    // Ausgabeblatt, Bericht, Hilfe, Einstellungen
    void ausgabeblatt(bool niederschrift);
    void bericht();
    void zeigeHandbuch();
    void zeigeRegularien();
    void ueberPihkx();
    void einstellungenBearbeiten();

    pihkx::Sitzung *m_sitzung = nullptr;
    pihkx::PrueferListe m_liste;
    pihkx::Einstellungen m_einstellungen;
    QString m_listePfad;
    bool m_listeDefekt = false;
    QString m_dateiPfad;

    QStackedWidget *m_stapel = nullptr;
    QMap<QString, Ansicht *> m_ansichten;
    QList<QAction *> m_ansichtAktionen;
    SimulationsFenster *m_simFenster = nullptr;
    QAction *m_simAktion = nullptr;
};

// PIHKX – vorläufiges Hauptfenster ("Prüfansicht")
//
// Schlichte Oberfläche, um Rechenkern, Prüferverwaltung und Prüflingsdateien
// mit echten Eingaben auszuprobieren. Die eigentlichen Designs (Tabellenblatt,
// Karten, ...) folgen als eigene Views.
#pragma once

#include "einstellungen.h"
#include "pruefer.h"
#include "pruefling.h"
#include "rechner.h"

#include <QMainWindow>

class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;
class QTableWidgetItem;
class PruefungsTimer;
class QCheckBox;

class Hauptfenster : public QMainWindow {
    Q_OBJECT
public:
    explicit Hauptfenster(QWidget *parent = nullptr);

    // für Tests/Bildschirmfotos: anderer Ort der Prüferliste
    void setzePrueferListenPfad(const QString &pfad);
    bool oeffneDatei(const QString &pfad);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void baueMenue();
    void aktualisiere();
    void fuelleSimulation(QTableWidget *tabelle, const std::vector<pihkx::SimZeile> &zeilen,
                          const QString &bereichKurz);
    pihkx::Eingabe eingabe() const;
    pihkx::Mep gewaehlteMep() const;
    void setzeBeschriftungen();
    QString regelwerkId() const;

    // Prüferliste und Ausschuss
    void ladePrueferListe();
    bool speicherePrueferListe();
    void prueferVerwalten();
    void fuelleAusschussAuswahl(const QString &auswahlId);
    void ausschussGewechselt();
    void fuellePrueferTabelle();
    void aktualisiereBesetzung();
    void prueferHaekchenGeaendert(int zeile, int spalte, const QString &id, bool an);

    // Prüflingsdatei
    void neu();
    void oeffnen();
    bool speichern();
    bool speichernUnter();
    bool schreibe(const QString &pfad);
    pihkx::Pruefling sammle() const;
    void zeige(const pihkx::Pruefling &p);
    bool frageSpeichern();
    void setzeGeaendert(bool geaendert);
    void aktualisiereTitel();

    // Ausgabeblatt und Hilfe
    void ausgabeblatt(bool niederschrift);
    void bericht();
    void zeigeHandbuch();
    void zeigeRegularien();
    void ueberPihkx();
    bool mepOffen() const;
    void einstellungenBearbeiten();

    pihkx::Rechner m_rechner;
    pihkx::PrueferListe m_liste;
    pihkx::Einstellungen m_einstellungen;
    QString m_listePfad;
    bool m_listeDefekt = false;

    QString m_dateiPfad;
    bool m_geaendert = false;
    bool m_lade = false;
    PruefungsTimer *m_timer = nullptr;
    QList<pihkx::PrueferEintrag> m_eintraege;   // angezeigter Ausschuss mit Rollen
    QString m_dateiAusschussName;                // Ausschuss aus Datei, der nicht in der Liste ist

    QComboBox *m_regelwerk = nullptr;
    QLineEdit *m_name = nullptr;
    QCheckBox *m_wiederholung = nullptr;
    QCheckBox *m_uebernommen[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;

    QSpinBox *m_teil1 = nullptr;
    QSpinBox *m_doku = nullptr;
    QSpinBox *m_praes = nullptr;
    QSpinBox *m_schrift1 = nullptr;
    QSpinBox *m_schrift2 = nullptr;
    QSpinBox *m_wiso = nullptr;
    QComboBox *m_mepBereich = nullptr;
    QSpinBox *m_mepPunkte = nullptr;

    QLabel *m_lblTeil1 = nullptr;
    QLabel *m_lblSchrift1 = nullptr;
    QLabel *m_lblSchrift2 = nullptr;
    QLabel *m_lblWiso = nullptr;
    QLabel *m_lblProjekt = nullptr;

    QLabel *m_erProjekt = nullptr;
    QLabel *m_erSchrift1 = nullptr;
    QLabel *m_erSchrift2 = nullptr;
    QLabel *m_erWiso = nullptr;
    QLabel *m_erTeil1 = nullptr;
    QLabel *m_erTeil2 = nullptr;
    QLabel *m_erGesamt = nullptr;
    QLabel *m_erStatus = nullptr;
    QLabel *m_erRegeln = nullptr;

    QLabel *m_simPraesInfo = nullptr;
    QLabel *m_simMepInfo = nullptr;
    QTableWidget *m_simPraes = nullptr;
    QTableWidget *m_simMep = nullptr;

    QComboBox *m_ausschuss = nullptr;
    QTableWidget *m_prueferTabelle = nullptr;
    QLabel *m_besetzung = nullptr;

    bool m_aktualisiere = false;
};

// PIHKX – vorläufiges Hauptfenster ("Prüfansicht")
//
// Schlichte Oberfläche, um den Rechenkern mit echten Eingaben auszuprobieren.
// Die eigentlichen Designs (Tabellenblatt, Karten, ...) folgen als eigene Views.
#pragma once

#include "rechner.h"

#include <QMainWindow>

class QComboBox;
class QLabel;
class QSpinBox;
class QTableWidget;

class Hauptfenster : public QMainWindow {
    Q_OBJECT
public:
    explicit Hauptfenster(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void aktualisiere();
    void fuelleSimulation(QTableWidget *tabelle, const std::vector<pihkx::SimZeile> &zeilen,
                          const QString &bereichKurz);
    pihkx::Eingabe eingabe() const;
    pihkx::Mep gewaehlteMep() const;
    void setzeBeschriftungen();

    pihkx::Rechner m_rechner;

    QComboBox *m_regelwerk = nullptr;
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

    bool m_aktualisiere = false;
};

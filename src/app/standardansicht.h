// PIHKX – Ansicht „Standard“ (die Prüfansicht seit 1.0)
//
// Links Prüfling, Punkte, Ergebnis und Zeitmessung; rechts die beiden
// Simulationen und der Prüfungsausschuss.
#pragma once

#include "ansicht.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;

class StandardAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit StandardAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void fokusAufName() override;

private:
    void aktualisiereBeschriftungen();
    void aktualisiere();
    void baueAusschuss();

    bool m_fuelle = false;   // während die Ansicht sich selbst aktualisiert

    QComboBox *m_regelwerk = nullptr;
    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QCheckBox *m_wiederholung = nullptr;
    QCheckBox *m_uebernommen[pihkx::AnzahlBereiche] = {};

    QSpinBox *m_teil1 = nullptr;
    QSpinBox *m_doku = nullptr;
    QSpinBox *m_praes = nullptr;
    QSpinBox *m_schrift1 = nullptr;
    QSpinBox *m_schrift2 = nullptr;
    QSpinBox *m_wiso = nullptr;
    QComboBox *m_mepBereich = nullptr;
    QSpinBox *m_mepPunkte = nullptr;

    QLabel *m_lblTeil1 = nullptr;
    QLabel *m_lblProjekt = nullptr;
    QLabel *m_lblSchrift1 = nullptr;
    QLabel *m_lblSchrift2 = nullptr;
    QLabel *m_lblWiso = nullptr;

    QLabel *m_erTeil1 = nullptr;
    QLabel *m_erProjekt = nullptr;
    QLabel *m_erSchrift1 = nullptr;
    QLabel *m_erSchrift2 = nullptr;
    QLabel *m_erWiso = nullptr;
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
};

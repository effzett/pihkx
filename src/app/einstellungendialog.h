// PIHKX – Dialog „Einstellungen“
#pragma once

#include "einstellungen.h"
#include "pruefling.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QLabel;
class QSpinBox;

class EinstellungenDialog : public QDialog {
    Q_OBJECT
public:
    // beispiel: aktueller Prüfling für die Vorschau des Dateinamens
    EinstellungenDialog(const pihkx::Einstellungen &e, const pihkx::Pruefling &beispiel, QWidget *parent = nullptr);

    pihkx::Einstellungen einstellungen() const;

private:
    void aktualisiereVorschau();
    void setzeStandard();

    pihkx::Pruefling m_beispiel;
    QComboBox *m_start = nullptr;
    QSpinBox *m_soll = nullptr;
    QComboBox *m_ansicht = nullptr;
    QLineEdit *m_ordner = nullptr;
    QCheckBox *m_ordnerMerken = nullptr;
    QComboBox *m_teil[3] = {nullptr, nullptr, nullptr};
    QComboBox *m_trenner = nullptr;
    QComboBox *m_leerzeichen = nullptr;
    QComboBox *m_datum = nullptr;
    QLabel *m_vorschau = nullptr;
};

// PIHKX – Ansicht „Karten“ (Entwurf 1)
//
// Hell und ruhig: Prüfling und Zeitmessung oben, links die Karten „Teil 1“,
// „Teil 2“ (mit MEP-Spalte) und „Ergebnis“ (drei große Kacheln), rechts die
// Simulationen als Tabellen und der Prüfungsausschuss.
#pragma once

#include "ansicht.h"

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QFrame;
class QLabel;
class QLineEdit;
class QRadioButton;
class QSpinBox;
class QTableWidget;

class KartenAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit KartenAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void fokusAufName() override;

protected:
    void changeEvent(QEvent *e) override;

private:
    enum Zeile { ZT1, ZT21a, ZT21b, ZT22, ZT23, ZT24, ZAnzahl };

    struct ErgebnisKachel {
        QFrame *rahmen = nullptr;
        QLabel *kopf = nullptr;
        QLabel *zahl = nullptr;
        QLabel *note = nullptr;
    };

    void aktualisiereBeschriftungen();
    void aktualisiere();
    void baueAusschuss();
    ErgebnisKachel neueKachel(QWidget *parent);
    void setzeKachel(ErgebnisKachel &k, const QString &kopf, int punkte, const QString &flaeche);

    bool m_fuelle = false;
    bool m_stilWechsel = false;

    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QComboBox *m_regelwerk = nullptr;
    QComboBox *m_ausschuss = nullptr;
    QCheckBox *m_wiederholung = nullptr;

    QLabel *m_titel[ZAnzahl] = {};
    QSpinBox *m_punkte[ZAnzahl] = {};
    QLabel *m_note[ZAnzahl] = {};          // Plakette (T1, T22–T24)
    QCheckBox *m_b[ZAnzahl] = {};          // übernommen
    QRadioButton *m_mepWahl[ZAnzahl] = {}; // T22–T24
    QSpinBox *m_mep[ZAnzahl] = {};
    QLabel *m_mepPfeil[ZAnzahl] = {};
    QLabel *m_projektTitel = nullptr;
    QLabel *m_projektWert = nullptr;
    QLabel *m_projektNote = nullptr;
    QCheckBox *m_bProjekt = nullptr;
    QLabel *m_bKopf1 = nullptr;
    QLabel *m_bKopf2 = nullptr;
    QLabel *m_mepHinweis = nullptr;

    ErgebnisKachel m_kTeil1, m_kTeil2, m_kGesamt;

    QLabel *m_simPraesMarke = nullptr;
    QLabel *m_simMepTitel = nullptr;
    QLabel *m_simMepMarke = nullptr;
    QTableWidget *m_simPraes = nullptr;
    QTableWidget *m_simMep = nullptr;
    QLabel *m_simMepInfo = nullptr;

    QLabel *m_ausschussTitel = nullptr;
    QTableWidget *m_prueferTabelle = nullptr;
    QLabel *m_besetzung = nullptr;
};

// PIHKX – Ansicht „Bewertungsbogen“ (Entwurf 5)
//
// Links ein Blatt im Stil des IHK-Bogens: Kopf mit Prüfling, Tabelle mit
// Gewichtung, Punkten, MEP, Ergebnis und Note (als Ziffer), darunter das
// Prüfungsergebnis und der Prüfungsausschuss. Rechts Zeitmessung, die beiden
// Simulationen und die Datei mit Knöpfen.
#pragma once

#include "ansicht.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QFrame;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;

class BogenAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit BogenAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void fokusAufName() override;
    void zeigeDatei(const QString &pfad, const QString &arbeitsordner) override;

protected:
    void changeEvent(QEvent *e) override;

private:
    enum Zeile { ZT1, ZT21a, ZT21b, ZT22, ZT23, ZT24, ZTeil2, ZGesamt, ZAnzahl };
    enum Spalte { SBereich, SGewicht, SPunkte, SMep, SErgebnis, SNote, SB, SAnzahl };

    void baueTabelle();
    void aktualisiereBeschriftungen();
    void aktualisiere();
    void baueAusschuss();

    bool m_fuelle = false;
    bool m_stilWechsel = false;

    QLabel *m_untertitel = nullptr;
    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QComboBox *m_regelwerk = nullptr;
    QComboBox *m_ausschuss = nullptr;
    QCheckBox *m_wiederholung = nullptr;

    QTableWidget *m_tabelle = nullptr;
    QSpinBox *m_punkte[ZAnzahl] = {};
    QCheckBox *m_mepWahl[ZAnzahl] = {};
    QSpinBox *m_mep[ZAnzahl] = {};
    QCheckBox *m_b[ZAnzahl] = {};

    QFrame *m_ergebnisRahmen = nullptr;
    QLabel *m_ergebnisKopf = nullptr;
    QLabel *m_ergebnisWort = nullptr;
    QLabel *m_ergebnisText = nullptr;

    QTableWidget *m_prueferTabelle = nullptr;
    QLabel *m_besetzung = nullptr;

    QTableWidget *m_simPraes = nullptr;
    QTableWidget *m_simMep = nullptr;
    QLabel *m_simMepUnter = nullptr;
    QLabel *m_simMepLeer = nullptr;
    QLabel *m_datei = nullptr;
};

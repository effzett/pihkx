// PIHKX – Ansicht „Tabellenblatt“ (Entwurf 3)
//
// Kopfzeile mit Prüfling, Fachrichtung und Ausschuss; links eine Tabelle aller
// Prüfungsbereiche (Gewicht, Punkte, MEP, gewertet, Note) mit Teil 2 und
// Gesamtergebnis, darunter der Prüfungsausschuss; rechts Zeitmessung und die
// Simulationen als Reiter mit Markierung des aktuellen Werts.
#pragma once

#include "ansicht.h"

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTabWidget;
class QTableWidget;

class TabellenAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit TabellenAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void fokusAufName() override;

private:
    enum Zeile { ZTeil1Kopf, ZT1, ZTeil2Kopf, ZT21a, ZT21b, ZT21, ZT22, ZT23, ZT24, ZTeil2, ZGesamt, ZAnzahl };
    enum Spalte { SBereich, SGewicht, SPunkte, SMep, SGewertet, SNote, SB, SAnzahl };

    void baueTabelle();
    void aktualisiereBeschriftungen();
    void aktualisiere();
    void baueAusschuss();
    void setzeNote(int zeile, int punkte, bool fett = false);
    void setzeText(int zeile, int spalte, const QString &text, bool fett = false,
                   Qt::Alignment ausrichtung = Qt::AlignRight | Qt::AlignVCenter);

    bool m_fuelle = false;

    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QComboBox *m_regelwerk = nullptr;
    QComboBox *m_ausschuss = nullptr;
    QCheckBox *m_wiederholung = nullptr;

    QTableWidget *m_tabelle = nullptr;
    QSpinBox *m_punkte[ZAnzahl] = {};     // je Zeile, sofern Eingabe
    QSpinBox *m_mep[ZAnzahl] = {};        // T22, T23, T24
    QCheckBox *m_b[ZAnzahl] = {};         // übernommen (Wiederholung)
    QLabel *m_hinweis = nullptr;

    QLabel *m_ausschussTitel = nullptr;
    QTableWidget *m_prueferTabelle = nullptr;
    QLabel *m_besetzung = nullptr;

    QTabWidget *m_reiter = nullptr;
    QTableWidget *m_simPraes = nullptr;
    QTableWidget *m_simMep = nullptr;
    QLabel *m_simPraesInfo = nullptr;
    QLabel *m_simMepInfo = nullptr;
};

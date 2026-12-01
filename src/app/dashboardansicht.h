// PIHKX – Ansicht „Dashboard“ (Entwurf 2)
//
// Drei Spalten: links Prüfling, Zeitmessung, Prüfer und Datei mit Knöpfen;
// in der Mitte die Bereiche als Kacheln mit Ergebnis darunter; rechts die
// Simulationen als farbiger Balken (nicht bestanden / knapp / bestanden) mit
// Tabelle. Die Farben folgen der Palette – im Dunkelmodus wie im Entwurf.
#pragma once

#include "ansicht.h"

#include <vector>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QFrame;
class QLabel;
class QLineEdit;
class QSpinBox;
class QTableWidget;
class QToolButton;

namespace dashboard {
class SimBalken;
}

class DashboardAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit DashboardAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void fokusAufName() override;
    void zeigeDatei(const QString &pfad, const QString &arbeitsordner) override;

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

    bool m_fuelle = false;
    bool m_stilWechsel = false;

    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QComboBox *m_regelwerk = nullptr;
    QComboBox *m_ausschuss = nullptr;
    QCheckBox *m_wiederholung = nullptr;

    QLabel *m_kurz[ZAnzahl] = {};
    QLabel *m_name2[ZAnzahl] = {};
    QSpinBox *m_punkte[ZAnzahl] = {};
    QLabel *m_note[ZAnzahl] = {};
    QCheckBox *m_b[ZAnzahl] = {};
    QToolButton *m_mepKnopf[ZAnzahl] = {};
    QWidget *m_mepZeile[ZAnzahl] = {};
    QSpinBox *m_mep[ZAnzahl] = {};
    QLabel *m_mepGewertet[ZAnzahl] = {};
    QLabel *m_projektKurz = nullptr;
    QLabel *m_projektName = nullptr;
    QLabel *m_projektWert = nullptr;
    QLabel *m_projektNote = nullptr;
    QCheckBox *m_bProjekt = nullptr;
    QLabel *m_mepHinweis = nullptr;

    ErgebnisKachel m_kTeil1, m_kTeil2, m_kGesamt;

    QLabel *m_simPraesUnter = nullptr;
    dashboard::SimBalken *m_balkenPraes = nullptr;
    QTableWidget *m_simPraes = nullptr;
    QLabel *m_simMepUnter = nullptr;
    dashboard::SimBalken *m_balkenMep = nullptr;
    QTableWidget *m_simMep = nullptr;
    QLabel *m_simMepLeer = nullptr;

    QTableWidget *m_prueferTabelle = nullptr;
    QLabel *m_besetzung = nullptr;
    QLabel *m_datei = nullptr;
};

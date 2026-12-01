// PIHKX – Ansicht „Notenskala“ (Entwurf 4)
//
// Kopf mit Prüfling, Zeitmessung und den Ergebnissen Teil 1, Teil 2, Gesamt als
// Kacheln. Links je Prüfungsbereich ein Eingabefeld und ein Notenband (0–100,
// eingefärbt nach dem Notenschlüssel) mit Marke beim aktuellen Wert; darunter
// die Wahl der Ergänzungsprüfung und der Prüfungsausschuss als Schaltflächen.
// Rechts „Was wäre, wenn …“ für T21b und die Ergänzungsprüfung: ein Schieber
// zeigt die Vorschau (ändert nichts), Doppelklick oder Eingabetaste übernimmt.
#pragma once

#include "ansicht.h"

#include <vector>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QFrame;
class QGridLayout;
class QLabel;
class QLineEdit;
class QSpinBox;
class QToolButton;

namespace notenskala {
class Notenband;
class SimSchieber;
struct Kachel;
} // namespace notenskala

class NotenskalaAnsicht : public Ansicht {
    Q_OBJECT
public:
    explicit NotenskalaAnsicht(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);
    ~NotenskalaAnsicht() override;

    void fokusAufName() override;

    // Text der Schwellen einer Simulation, z. B. „0–3 T21 ungenügend → nicht bestanden · ab 46 bestanden“
    static QString schwellenText(const std::vector<pihkx::SimZeile> &zeilen, const QString &bereichKurz);

protected:
    void changeEvent(QEvent *e) override;

private:
    enum Zeile { ZT1, ZT21a, ZT21b, ZT22, ZT23, ZT24, ZAnzahl };

    struct SimKarte {
        QFrame *rahmen = nullptr;
        QLabel *titel = nullptr;
        QLabel *untertitel = nullptr;
        notenskala::SimSchieber *schieber = nullptr;
        notenskala::Kachel *kacheln[3] = {};
        QLabel *schwellen = nullptr;
        QLabel *leer = nullptr;
        std::vector<pihkx::SimZeile> zeilen;
        QString kurz;
    };

    void aktualisiereBeschriftungen();
    void aktualisiere();
    void baueAusschuss();
    void aktualisiereChips();
    void zeigeVorschau(SimKarte &k, int wert);
    SimKarte baueKarte();

    bool m_fuelle = false;
    bool m_stilWechsel = false;

    // Kopf
    QLineEdit *m_name = nullptr;
    QLineEdit *m_nummer = nullptr;
    QDateEdit *m_datum = nullptr;
    QComboBox *m_regelwerk = nullptr;
    QComboBox *m_ausschuss = nullptr;
    QCheckBox *m_wiederholung = nullptr;
    notenskala::Kachel *m_kTeil1 = nullptr;
    notenskala::Kachel *m_kTeil2 = nullptr;
    notenskala::Kachel *m_kGesamt = nullptr;

    // links
    QLabel *m_titel[ZAnzahl] = {};
    QSpinBox *m_punkte[ZAnzahl] = {};
    notenskala::Notenband *m_band[ZAnzahl] = {};
    QCheckBox *m_b[ZAnzahl] = {};          // übernommen (T21 an der Zeile „T21 gesamt“)
    QLabel *m_kopfProjekt = nullptr;
    QLabel *m_kopfSchrift = nullptr;
    QLabel *m_t21Titel = nullptr;
    QLabel *m_t21Wert = nullptr;
    QLabel *m_t21Note = nullptr;
    QCheckBox *m_bProjekt = nullptr;
    QLabel *m_bKopf = nullptr;

    QButtonGroup *m_mepGruppe = nullptr;
    QToolButton *m_mepKnopf[4] = {};       // keine, T22, T23, T24
    QSpinBox *m_mepPunkte = nullptr;
    QLabel *m_mepHinweis = nullptr;

    QGridLayout *m_chipRaster = nullptr;
    QList<QToolButton *> m_chips;
    QLabel *m_besetzung = nullptr;
    QLabel *m_ausschussTitel = nullptr;

    // rechts
    SimKarte m_simPraes;
    SimKarte m_simMep;
    pihkx::Mep m_simMepBereich = pihkx::Mep::Keine;
};

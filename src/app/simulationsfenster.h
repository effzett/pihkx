// PIHKX – Simulationsfenster: Ergebnisfläche P+F × MEP und Stufendiagramm P+F
//
// Eigenes, frei aufziehbares Fenster neben dem Hauptfenster (auch für einen
// zweiten Bildschirm). Es folgt der Sitzung: jede Änderung der Punkte rechnet
// die Grafik neu. Fadenkreuz bzw. Cursor zeigen eine Vorschau; erst
// „Werte übernehmen“ oder ein Doppelklick schreibt sie in den Prüfling.
//
// Alle Zahlen kommen aus dem Rechenkern (Rechner::flaeche, stufenPraesentation,
// exakt) und stimmen damit mit Ergebnis und Simulationstabellen überein.
#pragma once

#include "sitzung.h"

#include <QWidget>

#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QStackedWidget;
class QTabBar;

namespace simbild {
class Flaechenbild;
class Stufenbild;
}

class SimulationsFenster : public QWidget {
    Q_OBJECT
public:
    enum class Modus { Flaeche = 0, Stufen = 1 };

    explicit SimulationsFenster(pihkx::Sitzung *sitzung, QWidget *parent = nullptr);

    void setzeModus(Modus m);
    Modus modus() const { return m_modus; }

signals:
    void sichtbarGeaendert(bool sichtbar);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    enum class Bezug { Projekt = 0, Teil2 = 1, Gesamt = 2 };

    void ausSitzung();
    void baueMepAuswahl();
    void aktualisiere();
    void zeigeFlaeche();
    void zeigeStufen();
    void uebernehmen();

    // Cursor setzen; rasten: magnetisch einrasten (nur beim Ziehen in der Grafik,
    // nicht bei Reglern/Pfeiltasten, die sonst an einer Kante hängen blieben)
    void setzeFlaechenCursor(int pf, int mep, bool rasten);
    void setzeStufenCursor(int pf, bool rasten);
    void setzeZiel(int ziel, bool rasten);

    int stufenWert(int pf) const;
    QString bereichKurz(pihkx::Mep m) const;
    bool keineMepMoeglich() const;

    pihkx::Sitzung *m_sitzung;
    Modus m_modus = Modus::Flaeche;

    // Steuerelemente
    QTabBar *m_reiter = nullptr;
    QComboBox *m_mepAuswahl = nullptr;
    QLabel *m_mepAuswahlText = nullptr;
    QComboBox *m_faerbung = nullptr;
    QLabel *m_faerbungText = nullptr;
    QComboBox *m_bezug = nullptr;
    QLabel *m_bezugText = nullptr;
    QCheckBox *m_einrasten = nullptr;
    QStackedWidget *m_stapel = nullptr;
    simbild::Flaechenbild *m_flaechenbild = nullptr;
    simbild::Stufenbild *m_stufenbild = nullptr;
    QLabel *m_zonen = nullptr;
    QSlider *m_reglerPf = nullptr;
    QLabel *m_reglerPfWert = nullptr;
    QLabel *m_regler2Text = nullptr;
    QSlider *m_regler2 = nullptr;
    QLabel *m_regler2Wert = nullptr;
    QLabel *m_info = nullptr;
    QPushButton *m_uebernehmen = nullptr;

    // Zustand
    pihkx::Eingabe m_eingabe;
    pihkx::Mep m_mep = pihkx::Mep::Schrift1;
    pihkx::Flaeche m_flaeche;
    std::vector<pihkx::Stufe> m_stufen;
    int m_pf = 50;
    int m_mepPunkte = 50;
    int m_ziel = -1;                 // Zielwert im Stufendiagramm (-1: keiner)
    int m_syncPf = -1;               // zuletzt aus der Sitzung übernommene Werte
    int m_syncMep = -1;
    pihkx::Mep m_syncBereich = pihkx::Mep::Keine;
};

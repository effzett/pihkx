// PIHKX – Anzeige der Zeitmessung für Präsentation und Fachgespräch
//
// Zeigt eine Pruefungsuhr an (die Uhr selbst gehört zur Sitzung, damit sie beim
// Wechsel der Ansicht weiterläuft). Balken grün bis 80 % der Sollzeit, dann
// orange, ab Ende rot. Nach Ablauf steht die überzogene Zeit (+m:ss) da – auch
// nach „Stopp“, bis „Zurücksetzen“ gedrückt wird. „Weiter“ setzt fort.
#pragma once

#include "pruefungsuhr.h"

#include <QWidget>

class QLabel;
class QProgressBar;
class QPushButton;
class QTimer;

class PruefungsTimer : public QWidget {
    Q_OBJECT
public:
    // kompakt: ohne Text unter dem Balken (überzogene Zeit erscheint dann in der Anzeige)
    explicit PruefungsTimer(pihkx::Pruefungsuhr *uhr, QWidget *parent = nullptr, bool kompakt = false);

    // Anordnung untereinander für schmale Spalten: große Anzeige, Balken, Text, Knöpfe
    void stapeln();

protected:
    void changeEvent(QEvent *e) override;

private:
    void aktualisiere();

    pihkx::Pruefungsuhr *m_uhr;
    bool m_kompakt;
    QLabel *m_anzeige = nullptr;
    QLabel *m_ueberzogen = nullptr;
    QProgressBar *m_balken = nullptr;
    QPushButton *m_start = nullptr;
    QPushButton *m_reset = nullptr;
    QTimer *m_takt = nullptr;
};

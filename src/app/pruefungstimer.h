// PIHKX – Zeitmessung für Präsentation und Fachgespräch
//
// Zählt hoch; Balken grün bis 80 % der Sollzeit, dann orange, ab Ende rot.
// Nach Ablauf zeigt die Anzeige die überzogene Zeit (+m:ss) – auch nach „Stopp“,
// bis „Zurücksetzen“ gedrückt wird. „Start“ nach „Stopp“ setzt die Zeit fort.
#pragma once

#include <QElapsedTimer>
#include <QWidget>

class QLabel;
class QProgressBar;
class QPushButton;
class QTimer;

class PruefungsTimer : public QWidget {
    Q_OBJECT
public:
    explicit PruefungsTimer(QWidget *parent = nullptr);

    void setzeSollzeit(int minuten);
    int sollzeitMinuten() const { return m_sollSekunden / 60; }

    // bisher gemessene Zeit in Sekunden (ohne laufenden Abschnitt, wenn gestoppt)
    int sekunden() const;
    // setzt die Zeit (z. B. beim Laden einer Prüflingsdatei); hält einen laufenden Timer an
    void setzeSekunden(int sekunden);
    bool laeuft() const { return m_laeuft; }

signals:
    void zeitGeaendert(int sekunden);   // bei Start, Stopp und Zurücksetzen

protected:
    void changeEvent(QEvent *e) override;

private:
    void startStopp();
    void zuruecksetzen();
    void aktualisiere();

    QLabel *m_anzeige = nullptr;
    QLabel *m_ueberzogen = nullptr;
    QProgressBar *m_balken = nullptr;
    QPushButton *m_start = nullptr;
    QPushButton *m_reset = nullptr;
    QTimer *m_takt = nullptr;
    QElapsedTimer m_uhr;
    int m_bisher = 0;          // Sekunden aus früheren Abschnitten
    int m_sollSekunden = 15 * 60;
    bool m_laeuft = false;
};

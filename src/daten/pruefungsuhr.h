// PIHKX – Zeitmessung (Logik, ohne Oberfläche)
//
// Eine Uhr für alle Ansichten: Wechselt man die Ansicht, läuft die Messung weiter.
#pragma once

#include <QElapsedTimer>
#include <QObject>

namespace pihkx {

class Pruefungsuhr : public QObject {
    Q_OBJECT
public:
    explicit Pruefungsuhr(QObject *parent = nullptr) : QObject(parent) {}

    int sekunden() const { return m_bisher + (m_laeuft ? static_cast<int>(m_uhr.elapsed() / 1000) : 0); }
    bool laeuft() const { return m_laeuft; }
    int sollSekunden() const { return m_soll; }

    void setzeSollMinuten(int minuten)
    {
        m_soll = qMax(1, minuten) * 60;
        emit zustandGeaendert();
    }

    void start()
    {
        if (m_laeuft)
            return;
        m_uhr.start();
        m_laeuft = true;
        emit zustandGeaendert();
        emit zeitGeaendert();
    }

    void stopp()
    {
        if (!m_laeuft)
            return;
        m_bisher = sekunden();
        m_laeuft = false;
        emit zustandGeaendert();
        emit zeitGeaendert();
    }

    void zuruecksetzen()
    {
        setzeSekunden(0);
        emit zeitGeaendert();
    }

    // z. B. beim Laden eines Prüflings; hält eine laufende Messung an (kein zeitGeaendert)
    void setzeSekunden(int s)
    {
        m_laeuft = false;
        m_bisher = qMax(0, s);
        emit zustandGeaendert();
    }

signals:
    void zustandGeaendert();   // Start, Stopp, Zurücksetzen, Sollzeit, Laden
    void zeitGeaendert();      // vom Benutzer ausgelöst (Prüfling gilt als geändert)

private:
    QElapsedTimer m_uhr;
    int m_bisher = 0;
    int m_soll = 15 * 60;
    bool m_laeuft = false;
};

} // namespace pihkx

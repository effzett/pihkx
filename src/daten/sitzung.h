// PIHKX – Sitzung: der aktuelle Prüfling mit allen Regeln der Eingabe
//
// Hält den Zustand, den alle Ansichten (Standard, Tabellenblatt, …) gemeinsam
// zeigen und ändern: Fachrichtung, Prüfling, Punkte, Ergänzungsprüfung,
// Wiederholung, Ausschuss mit Rollen und die Zeitmessung. Ansichten lesen über
// die Getter, ändern über die Setter und hören auf die Signale; die Rechen- und
// Plausibilitätslogik (z. B. MEP nur in zulässigen Bereichen) liegt hier.
#pragma once

#include "pruefer.h"
#include "pruefling.h"
#include "pruefungsuhr.h"
#include "rechner.h"

#include <QObject>
#include <QPair>

namespace pihkx {

class Sitzung : public QObject {
    Q_OBJECT
public:
    enum class Feld { Teil1, Doku, Praesentation, Schrift1, Schrift2, Wiso };
    enum class Rolle { Erstkorrektur, Zweitkorrektur, Anwesend };

    // Auswahl im Ausschuss-Feld: ein Ausschuss der Liste, der Ausschuss aus der
    // Datei (nicht in der Liste) oder „keiner angelegt“
    static const char *const DateiAusschussId;   // "__datei__"

    explicit Sitzung(QObject *parent = nullptr);

    // ---- Lesen
    const Rechner &rechner() const { return m_rechner; }
    const Regelwerk &regelwerk() const { return m_rechner.regeln(); }
    QString regelwerkId() const { return m_p.regelwerk; }
    const QString &name() const { return m_p.name; }
    const QString &nummer() const { return m_p.nummer; }
    QDate datum() const { return m_p.datum; }
    const Eingabe &punkte() const { return m_p.punkte; }   // mep = gewählter Bereich (auch geplant)
    Mep mepBereich() const { return m_p.punkte.mep; }
    bool mepOffen() const { return m_p.mepOffen && m_p.punkte.mep != Mep::Keine; }
    bool wiederholung() const { return m_p.wiederholung; }
    bool uebernommen(Bereich b) const { return m_p.uebernommen[static_cast<int>(b)]; }
    Eingabe rechenEingabe() const { return m_p.rechenEingabe(); }
    Ergebnis ergebnis() const { return m_rechner.bewerte(m_p.rechenEingabe()); }

    const PrueferListe &liste() const { return m_liste; }
    QList<QPair<QString, QString>> ausschussAuswahl() const;   // (id, Anzeige)
    QString ausschussId() const { return m_ausschussId; }
    QString dateiAusschussName() const { return m_dateiAusschussName; }
    // true, wenn ein Wechsel zu Ausschuss id Rollen aus der Datei nicht übernehmen kann
    // (aktuell Datei-Ausschuss, beteiligte Prüfer im Zielausschuss nicht vorhanden)
    bool verwirftDateiRollen(const QString &id) const;
    const QList<PrueferEintrag> &pruefer() const { return m_p.pruefer; }
    BesetzungsBefund besetzung() const { return pruefeBesetzung(m_p.pruefer); }

    Pruefungsuhr *uhr() const { return m_uhr; }

    // vollständiger Prüfling zum Speichern/Drucken (inkl. Ausschuss und Zeit)
    Pruefling alsPruefling() const;

    bool istGeaendert() const { return m_geaendert; }

    // ---- Ändern (markieren den Prüfling als geändert)
    void setzeRegelwerk(const QString &id);
    void setzeName(const QString &s);
    void setzeNummer(const QString &s);
    void setzeDatum(const QDate &d);
    void setzePunkte(Feld f, int punkte);
    // Bereich der Ergänzungsprüfung; nur zulässige Bereiche (sonst false). Punkte danach „offen“.
    bool setzeMepBereich(Mep m);
    // Punkte der Ergänzungsprüfung; < 0 = offen (geplant, nicht eingerechnet)
    void setzeMepPunkte(int punkte);
    void setzeWiederholung(bool an);
    void setzeUebernommen(Bereich b, bool an);
    void waehleAusschuss(const QString &id);
    void setzeRolle(int zeile, Rolle r, bool an);

    // ---- Ganze Vorgänge (setzen „geändert“ zurück)
    void setzeListe(const PrueferListe &liste);   // nach „Prüfer verwalten“; Auswahl bleibt möglichst
    // Neuer Prüfling: Punkte und Korrektoren weg; Anwesenheit bleibt (gleicher Prüfungstag),
    // außer auchAnwesenheit (wie „Prüfling Reset“ mit „Incl. anwesende Prüfer“ in PIHK)
    void neu(bool auchAnwesenheit = false);
    void lade(const Pruefling &p);
    void setzeGeaendert(bool g);

signals:
    void geaendert();             // Werte (Punkte, Prüfling, Rollen, MEP, Wiederholung)
    void regelwerkGeaendert();    // Beschriftungen der Bereiche
    void ausschussGeaendert();    // Auswahl oder Liste der Prüfer neu aufgebaut
    void aenderungsStatus(bool geaendert);

private:
    void geaendertIntern();
    void pruefeMep();             // unzulässig gewordene MEP verwerfen
    void baueEintraege(const QString &id);   // Prüfer des Ausschusses, Rollen gleicher Prüfer behalten

    Pruefling m_p;
    Rechner m_rechner;
    PrueferListe m_liste;
    QString m_ausschussId;
    QString m_dateiAusschussName;
    QList<PrueferEintrag> m_dateiPruefer;   // Prüfer/Rollen des Datei-Ausschusses (für den Rückweg)
    Pruefungsuhr *m_uhr = nullptr;
    bool m_geaendert = false;
};

} // namespace pihkx

#include "sitzung.h"

namespace pihkx {

const char *const Sitzung::DateiAusschussId = "__datei__";

Sitzung::Sitzung(QObject *parent) : QObject(parent), m_uhr(new Pruefungsuhr(this))
{
    m_p.datum = QDate::currentDate();
    m_p.punkte.mep = Mep::Keine;
    m_p.mepOffen = true;
    connect(m_uhr, &Pruefungsuhr::zeitGeaendert, this, [this] { setzeGeaendert(true); });
}

// ----------------------------------------------------------------------
// Lesen

QList<QPair<QString, QString>> Sitzung::ausschussAuswahl() const
{
    QList<QPair<QString, QString>> l;
    for (const Ausschuss *a : m_liste.ausschuesseFuer(m_p.regelwerk))
        l.append({a->id, a->name});
    if (!m_dateiAusschussName.isEmpty())
        l.append({QLatin1String(DateiAusschussId), tr("%1 (nur in der Datei)").arg(m_dateiAusschussName)});
    if (l.isEmpty())
        l.append({QString(), tr("– kein Ausschuss für diese Fachrichtung angelegt –")});
    return l;
}

Pruefling Sitzung::alsPruefling() const
{
    Pruefling p = m_p;
    if (p.punkte.mep == Mep::Keine)
        p.mepOffen = false;
    p.ausschussId.clear();
    p.ausschussName.clear();
    if (m_ausschussId == QLatin1String(DateiAusschussId)) {
        p.ausschussName = m_dateiAusschussName;
    } else if (const Ausschuss *a = m_liste.findeAusschuss(m_ausschussId)) {
        p.ausschussId = a->id;
        p.ausschussName = a->name;
    }
    p.pruefungszeitSekunden = m_uhr->sekunden();
    if (!p.wiederholung)
        for (bool &u : p.uebernommen)
            u = false;
    return p;
}

// ----------------------------------------------------------------------
// Ändern

void Sitzung::geaendertIntern()
{
    setzeGeaendert(true);
    emit geaendert();
}

void Sitzung::setzeGeaendert(bool g)
{
    const bool alt = m_geaendert;
    m_geaendert = g;
    if (alt != g)
        emit aenderungsStatus(g);
}

void Sitzung::setzeRegelwerk(const QString &id)
{
    const Regelwerk *rw = Regelwerk::finde(id.toStdString());
    if (!rw || id == m_p.regelwerk)
        return;
    m_p.regelwerk = id;
    m_rechner = Rechner(*rw);
    emit regelwerkGeaendert();
    // Ausschüsse gehören zu einer Fachrichtung
    const auto auswahl = ausschussAuswahl();
    baueEintraege(auswahl.isEmpty() ? QString() : auswahl.first().first);
    pruefeMep();
    geaendertIntern();
}

void Sitzung::setzeName(const QString &s)
{
    if (s == m_p.name)
        return;
    m_p.name = s;
    geaendertIntern();
}

void Sitzung::setzeNummer(const QString &s)
{
    if (s == m_p.nummer)
        return;
    m_p.nummer = s;
    geaendertIntern();
}

void Sitzung::setzeDatum(const QDate &d)
{
    if (d == m_p.datum)
        return;
    m_p.datum = d;
    geaendertIntern();
}

void Sitzung::setzePunkte(Feld f, int punkte)
{
    punkte = qBound(0, punkte, 100);
    int *ziel = nullptr;
    switch (f) {
    case Feld::Teil1: ziel = &m_p.punkte.teil1; break;
    case Feld::Doku: ziel = &m_p.punkte.doku; break;
    case Feld::Praesentation: ziel = &m_p.punkte.praesentation; break;
    case Feld::Schrift1: ziel = &m_p.punkte.schrift1; break;
    case Feld::Schrift2: ziel = &m_p.punkte.schrift2; break;
    case Feld::Wiso: ziel = &m_p.punkte.wiso; break;
    }
    if (*ziel == punkte)
        return;
    *ziel = punkte;
    pruefeMep();
    geaendertIntern();
}

void Sitzung::pruefeMep()
{
    if (m_p.punkte.mep == Mep::Keine)
        return;
    // Zulässigkeit hängt nur von den Punkten ohne MEP ab
    Eingabe ohne = m_p.punkte;
    ohne.mep = Mep::Keine;
    if (!m_rechner.mepZulaessig(ohne, m_p.punkte.mep)) {
        m_p.punkte.mep = Mep::Keine;
        m_p.mepOffen = true;
    }
}

bool Sitzung::setzeMepBereich(Mep m)
{
    if (m == m_p.punkte.mep)
        return true;
    if (m != Mep::Keine) {
        Eingabe ohne = m_p.punkte;
        ohne.mep = Mep::Keine;
        if (!m_rechner.mepZulaessig(ohne, m))
            return false;
    }
    m_p.punkte.mep = m;
    // neuer Bereich: Punkte zunächst offen (geplant), statt sofort mit 0 zu rechnen
    m_p.mepOffen = true;
    m_p.punkte.mepPunkte = 0;
    geaendertIntern();
    return true;
}

void Sitzung::setzeMepPunkte(int punkte)
{
    const bool offen = punkte < 0;
    const int wert = offen ? 0 : qMin(punkte, 100);
    if (offen == m_p.mepOffen && wert == m_p.punkte.mepPunkte)
        return;
    m_p.mepOffen = offen;
    m_p.punkte.mepPunkte = wert;
    geaendertIntern();
}

void Sitzung::setzeWiederholung(bool an)
{
    if (an == m_p.wiederholung)
        return;
    m_p.wiederholung = an;
    geaendertIntern();
}

void Sitzung::setzeUebernommen(Bereich b, bool an)
{
    bool &u = m_p.uebernommen[static_cast<int>(b)];
    if (u == an)
        return;
    u = an;
    geaendertIntern();
}

void Sitzung::baueEintraege(const QString &id)
{
    const bool warDatei = m_ausschussId == QLatin1String(DateiAusschussId);
    const bool wirdDatei = id == QLatin1String(DateiAusschussId);
    if (warDatei && !wirdDatei)
        m_dateiPruefer = m_p.pruefer;   // Rollen aus der Datei für den Rückweg sichern
    m_ausschussId = id;
    if (wirdDatei) {
        m_p.pruefer = m_dateiPruefer;
    } else {
        QList<PrueferEintrag> neu;
        if (const Ausschuss *a = m_liste.findeAusschuss(id)) {
            for (const QString &pid : a->mitglieder) {
                const Pruefer *p = m_liste.findePruefer(pid);
                if (!p)
                    continue;
                PrueferEintrag e;
                e.id = p->id;
                e.name = p->name;
                for (const PrueferEintrag &alt : m_p.pruefer)
                    if (alt.id == p->id) {
                        e.k1 = alt.k1;
                        e.k2 = alt.k2;
                        e.anwesend = alt.anwesend;
                    }
                neu.append(e);
            }
        }
        m_p.pruefer = neu;
    }
    emit ausschussGeaendert();
}

bool Sitzung::verwirftDateiRollen(const QString &id) const
{
    if (m_ausschussId != QLatin1String(DateiAusschussId) || id == m_ausschussId)
        return false;
    const Ausschuss *a = m_liste.findeAusschuss(id);
    for (const PrueferEintrag &e : m_p.pruefer)
        if ((e.k1 || e.k2 || e.anwesend) && !(a && a->mitglieder.contains(e.id)))
            return true;
    return false;
}

void Sitzung::waehleAusschuss(const QString &id)
{
    if (id == m_ausschussId)
        return;
    bool bekannt = false;   // nur Einträge der Auswahl (z. B. kein veralteter Wert aus den Einstellungen)
    for (const auto &a : ausschussAuswahl())
        bekannt = bekannt || a.first == id;
    if (!bekannt)
        return;
    baueEintraege(id);
    geaendertIntern();
}

void Sitzung::setzeRolle(int zeile, Rolle r, bool an)
{
    if (zeile < 0 || zeile >= m_p.pruefer.size())
        return;
    PrueferEintrag &e = m_p.pruefer[zeile];
    bool &wert = r == Rolle::Erstkorrektur ? e.k1 : r == Rolle::Zweitkorrektur ? e.k2 : e.anwesend;
    if (wert == an)
        return;
    wert = an;
    geaendertIntern();
}

// ----------------------------------------------------------------------
// Ganze Vorgänge

void Sitzung::setzeListe(const PrueferListe &liste)
{
    m_liste = liste;
    QString id = m_ausschussId;
    bool vorhanden = false;
    for (const auto &a : ausschussAuswahl())
        vorhanden = vorhanden || a.first == id;
    if (!vorhanden) {
        const auto auswahl = ausschussAuswahl();
        id = auswahl.isEmpty() ? QString() : auswahl.first().first;
    }
    baueEintraege(id);   // Mitglieder können sich geändert haben
    emit geaendert();
}

void Sitzung::neu(bool auchAnwesenheit)
{
    const QString regelwerk = m_p.regelwerk;
    const QList<PrueferEintrag> alt = m_p.pruefer;
    m_p = Pruefling();
    m_p.regelwerk = regelwerk;
    m_p.datum = QDate::currentDate();
    m_p.mepOffen = true;
    // Korrektoren zurücksetzen, Anwesenheit bleibt (gleicher Prüfungstag)
    m_p.pruefer = alt;
    for (PrueferEintrag &e : m_p.pruefer) {
        e.k1 = e.k2 = false;
        if (auchAnwesenheit)
            e.anwesend = false;
    }
    m_uhr->setzeSekunden(0);
    if (!m_dateiAusschussName.isEmpty() || m_ausschussId == QLatin1String(DateiAusschussId)) {
        m_dateiAusschussName.clear();
        const auto auswahl = ausschussAuswahl();
        baueEintraege(auswahl.isEmpty() ? QString() : auswahl.first().first);
        m_dateiPruefer.clear();
    } else {
        emit ausschussGeaendert();
    }
    emit geaendert();
    setzeGeaendert(false);
}

void Sitzung::lade(const Pruefling &p)
{
    const bool neuesRegelwerk = p.regelwerk != m_p.regelwerk;
    m_p = p;
    if (const Regelwerk *rw = Regelwerk::finde(p.regelwerk.toStdString()))
        m_rechner = Rechner(*rw);
    if (m_p.punkte.mep == Mep::Keine)
        m_p.mepOffen = true;
    m_uhr->setzeSekunden(p.pruefungszeitSekunden);
    if (neuesRegelwerk)
        emit regelwerkGeaendert();

    // Ausschuss: aus der Prüferliste, sonst so wie in der Datei
    const Ausschuss *a = m_liste.findeAusschuss(p.ausschussId);
    const bool ohneAusschuss = p.ausschussId.isEmpty() && p.ausschussName.isEmpty() && p.pruefer.isEmpty();
    if (ohneAusschuss) {
        // Datei ohne Ausschuss und ohne Prüfer (z. B. erzeugte Testdaten): wie bei einem
        // neuen Prüfling den Ausschuss aus der Prüferliste nehmen – den bisherigen, wenn er
        // zur Fachrichtung passt, sonst den ersten. Kein leerer Pseudo-Ausschuss.
        m_dateiAusschussName.clear();
        if (m_ausschussId == QLatin1String(DateiAusschussId))
            m_ausschussId.clear();   // kein Datei-Ausschuss mehr: nichts sichern
        m_dateiPruefer.clear();
        const auto auswahl = ausschussAuswahl();
        QString id = auswahl.isEmpty() ? QString() : auswahl.first().first;
        for (const auto &x : auswahl)
            if (!m_ausschussId.isEmpty() && x.first == m_ausschussId)
                id = m_ausschussId;
        baueEintraege(id);
    } else if (a && a->regelwerk == p.regelwerk) {
        m_dateiAusschussName.clear();
        m_ausschussId.clear();   // vorherigen Datei-Ausschuss nicht sichern
        m_dateiPruefer.clear();
        baueEintraege(a->id);   // aktuelle Mitglieder mit den Rollen aus der Datei
        // Prüfer aus der Datei, die nicht mehr im Ausschuss sind, trotzdem zeigen
        for (const PrueferEintrag &e : p.pruefer) {
            bool da = false;
            for (const PrueferEintrag &x : m_p.pruefer)
                da = da || x.id == e.id;
            if (!da) {
                PrueferEintrag kopie = e;
                kopie.name += tr(" (nicht mehr im Ausschuss)");
                m_p.pruefer.append(kopie);
            }
        }
        emit ausschussGeaendert();
    } else {
        m_dateiAusschussName = p.ausschussName.isEmpty() ? tr("unbekannter Ausschuss") : p.ausschussName;
        m_p.pruefer = p.pruefer;
        m_dateiPruefer = p.pruefer;
        m_ausschussId.clear();
        baueEintraege(QLatin1String(DateiAusschussId));
    }
    emit geaendert();
    setzeGeaendert(false);
}

} // namespace pihkx

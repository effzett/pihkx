#include "bericht.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QStringList>

#include <algorithm>

namespace pihkx {

namespace {

QString esc(const QString &s) { return s.toHtmlEscaped(); }
QString zahl(int n) { return QString::number(n); }
int note(int punkte) { return notenZiffer(noteAusPunkten(punkte)); }
QString datumText(const QDate &d) { return d.isValid() ? d.toString(QStringLiteral("dd.MM.yyyy")) : QStringLiteral("–"); }

const Regelwerk &regelwerkVon(const Pruefling &p)
{
    const Regelwerk *rw = Regelwerk::finde(p.regelwerk.toStdString());
    return rw ? *rw : Regelwerk::standard();
}

// Punktzelle eines Bereichs von Teil 2: rot unter 50, fett rot unter 30
QString bereichZelle(int punkte, const QString &zusatz = QString())
{
    QString t = zahl(punkte);
    if (istUngenuegend(punkte))
        t = QStringLiteral("<b>%1</b>").arg(t);
    if (!istAusreichend(punkte))
        t = QStringLiteral("<span class='schlecht'>%1</span>").arg(t);
    return QStringLiteral("<td class='r'>%1%2</td>").arg(t, zusatz);
}

QString namenMit(const QList<PrueferEintrag> &pruefer, bool PrueferEintrag::*rolle)
{
    QStringList namen;
    for (const PrueferEintrag &pe : pruefer)
        if (pe.*rolle)
            namen << pe.name;
    return namen.isEmpty() ? QStringLiteral("–") : esc(namen.join(QStringLiteral(", ")));
}

const char *const Stil = R"(
p { margin: 1px 0; }
p.h1 { font-size: 13pt; font-weight: bold; margin-bottom: 2px; }
p.h2 { font-size: 10pt; font-weight: bold; margin-top: 10px; margin-bottom: 3px; }
table.liste { border-collapse: collapse; border-color: #999; border-style: solid; }
table.liste td, table.liste th { border-color: #999; border-style: solid; padding: 2px 4px; }
th { background-color: #e8e8e8; font-weight: bold; text-align: left; }
th.r, td.r { text-align: right; }
th.c, td.c { text-align: center; }
.klein { font-size: 7pt; color: #555; }
.gut { color: #1f7a3f; font-weight: bold; }
.schlecht { color: #b3261e; }
)";

} // namespace

BerichtDaten ladeBerichtsordner(const QString &ordner)
{
    BerichtDaten d;
    d.ordner = QDir(ordner).absolutePath();
    const QFileInfoList dateien =
        QDir(ordner).entryInfoList({QStringLiteral("*.json")}, QDir::Files | QDir::Readable, QDir::Name);
    for (const QFileInfo &fi : dateien) {
        Pruefling p;
        QString fehler;
        if (!Pruefling::laden(fi.absoluteFilePath(), p, &fehler)) {
            d.uebersprungen.append({fi.fileName(), fehler});
            continue;
        }
        const Rechner r(regelwerkVon(p));
        d.eintraege.append({fi.fileName(), p, r.bewerte(p.punkte)});
    }
    std::stable_sort(d.eintraege.begin(), d.eintraege.end(), [](const BerichtEintrag &a, const BerichtEintrag &b) {
        if (a.pruefling.datum != b.pruefling.datum)
            return a.pruefling.datum < b.pruefling.datum;
        return QString::localeAwareCompare(a.pruefling.name, b.pruefling.name) < 0;
    });
    return d;
}

QString berichtDateiname(const BerichtDaten &daten)
{
    QDate erstes;
    for (const BerichtEintrag &e : daten.eintraege)
        if (e.pruefling.datum.isValid() && (!erstes.isValid() || e.pruefling.datum < erstes))
            erstes = e.pruefling.datum;
    if (!erstes.isValid())
        erstes = QDate::currentDate();
    return QStringLiteral("Bericht_%1.pdf").arg(erstes.toString(QStringLiteral("yyyyMMdd")));
}

QString berichtHtml(const BerichtDaten &daten, const QString &programmVersion)
{
    // Kopfangaben sammeln
    QDate von, bis;
    QStringList ausschuesse, fachrichtungen;
    for (const BerichtEintrag &e : daten.eintraege) {
        const QDate d = e.pruefling.datum;
        if (d.isValid()) {
            if (!von.isValid() || d < von)
                von = d;
            if (!bis.isValid() || d > bis)
                bis = d;
        }
        if (!e.pruefling.ausschussName.isEmpty() && !ausschuesse.contains(e.pruefling.ausschussName))
            ausschuesse << e.pruefling.ausschussName;
        const QString fr = QString::fromStdString(regelwerkVon(e.pruefling).fachrichtung);
        if (!fachrichtungen.contains(fr))
            fachrichtungen << fr;
    }
    const QString zeitraum = !von.isValid() ? QStringLiteral("–")
                             : von == bis   ? datumText(von)
                                            : QStringLiteral("%1 – %2").arg(datumText(von), datumText(bis));

    QString h = QStringLiteral("<html><head><style>%1</style></head>"
                               "<body style=\"font-family: 'Helvetica Neue', Arial, sans-serif; font-size: 8pt;\">")
                    .arg(QLatin1String(Stil));
    h += QStringLiteral("<p class='h1'>Prüfungsbericht – Abschlussprüfung Teil 2</p>");
    h += QStringLiteral("<table cellpadding='1'>"
                        "<tr><td>Prüfungstag</td><td><b>%1</b></td><td width='30'></td>"
                        "<td>Ausschuss</td><td><b>%2</b></td></tr>"
                        "<tr><td>Fachrichtung</td><td>%3</td><td></td><td>Prüflinge</td><td>%4</td></tr>"
                        "</table>")
             .arg(esc(zeitraum), esc(ausschuesse.isEmpty() ? QStringLiteral("–") : ausschuesse.join(QStringLiteral(", "))),
                  esc(fachrichtungen.isEmpty() ? QStringLiteral("–") : fachrichtungen.join(QStringLiteral(", "))))
             .arg(daten.eintraege.size());

    // Liste
    h += QStringLiteral(
        "<p></p><table class='liste' width='100%' cellspacing='0'><thead><tr>"
        "<th class='r'>Nr.</th><th>Datum</th><th>Prüfling</th>"
        "<th class='r'>T1</th><th class='r'>T21</th><th class='r'>T22</th><th class='r'>T23</th>"
        "<th class='r'>T24</th><th>MEP</th><th class='r'>Teil 2</th><th class='r'>Gesamt</th>"
        "<th>Ergebnis</th><th>Erstkorrektur</th><th>Zweitkorrektur</th></tr></thead>");
    int nr = 0;
    int bestanden = 0, mitMep = 0, summeGesamt = 0;
    int spiegel[7] = {0, 0, 0, 0, 0, 0, 0};
    QMap<QString, int> anzahlK1, anzahlK2;
    for (const BerichtEintrag &e : daten.eintraege) {
        const Pruefling &p = e.pruefling;
        const Ergebnis &erg = e.ergebnis;
        const bool ok = erg.bestehen.bestanden();
        ++nr;
        bestanden += ok ? 1 : 0;
        summeGesamt += erg.gesamt;
        ++spiegel[note(erg.gesamt)];
        for (const PrueferEintrag &pe : p.pruefer) {
            if (pe.k1)
                ++anzahlK1[pe.name];
            if (pe.k2)
                ++anzahlK2[pe.name];
        }

        QString mep = QStringLiteral("–");
        if (erg.mepAngewendet) {
            ++mitMep;
            const Regelwerk &rw = regelwerkVon(p);
            mep = QStringLiteral("%1: %2")
                      .arg(QString::fromStdString(rw.info(static_cast<Bereich>(static_cast<int>(p.punkte.mep) + 1)).kurz))
                      .arg(p.punkte.mepPunkte);
        } else if (p.punkte.mep != Mep::Keine) {
            mep = QStringLiteral("<span class='schlecht'>unzulässig</span>");
        } else if (!ok && erg.mepMoeglich()) {
            mep = QStringLiteral("<i>möglich</i>");
        }

        const QString name = p.name.isEmpty() ? QStringLiteral("(ohne Namen)") : p.name;
        h += QStringLiteral("<tr><td class='r'>%1</td><td>%2</td><td><b>%3</b>%4</td><td class='r'>%5</td>")
                 .arg(nr)
                 .arg(esc(datumText(p.datum)), esc(name),
                      p.nummer.isEmpty() ? QString()
                                         : QStringLiteral("<br/><span class='klein'>%1</span>").arg(esc(p.nummer)),
                      zahl(erg.werte.teil1));
        h += bereichZelle(erg.werte.projekt,
                          QStringLiteral("<br/><span class='klein'>%1 / %2</span>")
                              .arg(p.punkte.doku)
                              .arg(p.punkte.praesentation));
        h += bereichZelle(erg.werte.schrift1);
        h += bereichZelle(erg.werte.schrift2);
        h += bereichZelle(erg.werte.wiso);
        h += QStringLiteral("<td>%1</td>").arg(mep);
        h += QStringLiteral("<td class='r'>%1 (%2)</td><td class='r'><b>%3 (%4)</b></td>")
                 .arg(erg.teil2)
                 .arg(note(erg.teil2))
                 .arg(erg.gesamt)
                 .arg(note(erg.gesamt));
        h += QStringLiteral("<td>%1</td><td>%2</td><td>%3</td></tr>")
                 .arg(ok ? QStringLiteral("<span class='gut'>bestanden</span>")
                         : QStringLiteral("<span class='schlecht'><b>nicht bestanden</b></span>"),
                      namenMit(p.pruefer, &PrueferEintrag::k1), namenMit(p.pruefer, &PrueferEintrag::k2));
    }
    if (daten.eintraege.isEmpty())
        h += QStringLiteral("<tr><td colspan='14'>Keine Prüflingsdateien im Ordner.</td></tr>");
    h += QStringLiteral("</table>");
    // Legende der Bereichskürzel je vorkommender Fachrichtung
    QStringList gezeigt;
    for (const BerichtEintrag &e : daten.eintraege) {
        const Regelwerk &rw = regelwerkVon(e.pruefling);
        const QString id = QString::fromStdString(rw.id);
        if (gezeigt.contains(id))
            continue;
        gezeigt << id;
        QStringList teile;
        for (int b = 0; b < AnzahlBereiche; ++b) {
            const BereichInfo &bi = rw.bereiche[b];
            QString t = QStringLiteral("<b>%1</b> %2").arg(esc(QString::fromStdString(bi.kurz)),
                                                         esc(QString::fromStdString(bi.name)));
            if (static_cast<Bereich>(b) == Bereich::Projekt)
                t += QStringLiteral(" (darunter Dokumentation / Präsentation mit Fachgespräch)");
            teile << t;
        }
        h += QStringLiteral("<p class='klein'>%1%2</p>")
                 .arg(daten.eintraege.size() > 0 && fachrichtungen.size() > 1
                          ? QStringLiteral("%1: ").arg(esc(QString::fromStdString(rw.fachrichtung)))
                          : QString(),
                      teile.join(QStringLiteral(" · ")));
    }
    h += QStringLiteral("<p class='klein'>Bei einer Ergänzungsprüfung (MEP) steht im Bereich der verrechnete Wert. "
                        "Rot: unter 50 Punkten, fett: ungenügend. Teil 2 und Gesamt: Punkte (Note).</p>");

    // Zusammenfassung
    const int n = daten.eintraege.size();
    if (n > 0) {
        h += QStringLiteral("<p class='h2'>Zusammenfassung</p><table cellpadding='2'><tr><td valign='top'>");
        h += QStringLiteral("<table cellpadding='1'>"
                            "<tr><td>bestanden</td><td class='r'><b>%1</b></td></tr>"
                            "<tr><td>nicht bestanden</td><td class='r'><b>%2</b></td></tr>"
                            "<tr><td>mit Ergänzungsprüfung</td><td class='r'>%3</td></tr>"
                            "<tr><td>Mittel Gesamtergebnis</td><td class='r'>%4 Punkte</td></tr></table>")
                 .arg(bestanden)
                 .arg(n - bestanden)
                 .arg(mitMep)
                 .arg(QString::number(static_cast<double>(summeGesamt) / n, 'f', 1).replace(QLatin1Char('.'),
                                                                                           QLatin1Char(',')));
        h += QStringLiteral("</td><td width='40'></td><td valign='top'>"
                            "<table class='liste' cellspacing='0'><tr><th>Gesamtnote</th>");
        for (int i = 1; i <= 6; ++i)
            h += QStringLiteral("<th class='c'>%1</th>").arg(i);
        h += QStringLiteral("</tr><tr><td>Anzahl</td>");
        for (int i = 1; i <= 6; ++i)
            h += QStringLiteral("<td class='c'>%1</td>").arg(spiegel[i]);
        h += QStringLiteral("</tr></table></td><td width='40'></td><td valign='top'>");
        // Korrekturen je Prüfer
        QStringList alle = anzahlK1.keys();
        for (const QString &k : anzahlK2.keys())
            if (!alle.contains(k))
                alle << k;
        std::sort(alle.begin(), alle.end(),
                  [](const QString &a, const QString &b) { return QString::localeAwareCompare(a, b) < 0; });
        if (!alle.isEmpty()) {
            h += QStringLiteral("<table class='liste' cellspacing='0'><tr><th>Prüfer</th>"
                                "<th class='r'>Erstkorrektur</th><th class='r'>Zweitkorrektur</th></tr>");
            for (const QString &k : alle)
                h += QStringLiteral("<tr><td>%1</td><td class='r'>%2</td><td class='r'>%3</td></tr>")
                         .arg(esc(k))
                         .arg(anzahlK1.value(k))
                         .arg(anzahlK2.value(k));
            h += QStringLiteral("</table>");
        }
        h += QStringLiteral("</td></tr></table>");
    }

    if (!daten.uebersprungen.isEmpty()) {
        h += QStringLiteral("<p class='h2'>Nicht berücksichtigte Dateien</p>");
        for (const BerichtUebersprungen &u : daten.uebersprungen)
            h += QStringLiteral("<p class='klein'>%1: %2</p>").arg(esc(u.datei), esc(u.grund));
    }

    h += QStringLiteral("<p class='klein'><br/>Ordner: %1<br/>Erstellt mit PIHKX %2 am %3. Ergebnisse aus den "
                        "Punkten neu berechnet; kein amtliches Dokument.</p>")
             .arg(esc(QDir::toNativeSeparators(daten.ordner)), esc(programmVersion),
                  QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm")));
    h += QStringLiteral("</body></html>");
    return h;
}

} // namespace pihkx

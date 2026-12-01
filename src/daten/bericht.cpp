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

QString kuerzelMit(const QList<PrueferEintrag> &pruefer, bool PrueferEintrag::*rolle,
                   const QMap<QString, QString> &kuerzel)
{
    QStringList liste;
    for (const PrueferEintrag &pe : pruefer)
        if (pe.*rolle)
            liste << kuerzel.value(pe.name, pe.name);
    return liste.isEmpty() ? QStringLiteral("–") : esc(liste.join(QStringLiteral(", ")));
}

// Kürzel aus Vor- und Nachname, z. B. "Frank Zimmermann" -> "FZ"
QString grundKuerzel(const QString &name)
{
    const QStringList teile = name.simplified().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (teile.isEmpty())
        return QStringLiteral("?");
    if (teile.size() == 1)
        return teile.first().left(2);
    return QString(teile.first().at(0).toUpper()) + teile.last().at(0).toUpper();
}

// Eindeutige Kürzel für alle Namen: bei Gleichstand wird der Nachname verlängert (FZ -> FZi)
QMap<QString, QString> kuerzelFuer(QStringList namen)
{
    namen.removeDuplicates();
    QMap<QString, QString> ergebnis;
    QMap<QString, QStringList> nachKuerzel;
    for (const QString &n : namen)
        nachKuerzel[grundKuerzel(n)] << n;
    for (auto it = nachKuerzel.cbegin(); it != nachKuerzel.cend(); ++it) {
        if (it.value().size() == 1) {
            ergebnis[it.value().first()] = it.key();
            continue;
        }
        for (const QString &n : it.value()) {
            const QString nachname = n.simplified().section(QLatin1Char(' '), -1);
            QString k = it.key();
            int i = 1;
            // so lange verlängern, bis kein anderer Name dieser Gruppe dasselbe Kürzel ergibt
            for (; i < nachname.size(); ++i) {
                const QString kandidat = it.key() + nachname.mid(1, i);
                bool eindeutig = true;
                for (const QString &m : it.value())
                    if (m != n && it.key() + m.simplified().section(QLatin1Char(' '), -1).mid(1, i) == kandidat)
                        eindeutig = false;
                if (eindeutig) {
                    k = kandidat;
                    break;
                }
            }
            if (k == it.key())
                k = it.key() + QString::number(it.value().indexOf(n) + 1);
            ergebnis[n] = k;
        }
    }
    return ergebnis;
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
        d.eintraege.append({fi.fileName(), p, r.bewerte(p.rechenEingabe())});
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
        "<th>Ergebnis</th><th>K1</th><th>K2</th><th>anwesend</th></tr></thead>");
    QStringList alleNamen;
    for (const BerichtEintrag &e : daten.eintraege)
        for (const PrueferEintrag &pe : e.pruefling.pruefer)
            if (pe.k1 || pe.k2 || pe.anwesend)
                alleNamen << pe.name;
    const QMap<QString, QString> kuerzel = kuerzelFuer(alleNamen);

    int nr = 0;
    int bestanden = 0, mitMep = 0, summeGesamt = 0;
    int spiegel[7] = {0, 0, 0, 0, 0, 0, 0};
    QMap<QString, int> anzahlK1, anzahlK2, anzahlAnwesend;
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
            if (pe.anwesend)
                ++anzahlAnwesend[pe.name];
        }

        QString mep = QStringLiteral("–");
        if (erg.mepAngewendet) {
            ++mitMep;
            const Regelwerk &rw = regelwerkVon(p);
            mep = QStringLiteral("%1: %2")
                      .arg(QString::fromStdString(rw.info(static_cast<Bereich>(static_cast<int>(p.punkte.mep) + 1)).kurz))
                      .arg(p.punkte.mepPunkte);
        } else if (p.mepOffen && p.punkte.mep != Mep::Keine) {
            const Regelwerk &rw = regelwerkVon(p);
            mep = QStringLiteral("%1: <i>offen</i>")
                      .arg(QString::fromStdString(rw.info(static_cast<Bereich>(static_cast<int>(p.punkte.mep) + 1)).kurz));
        } else if (p.punkte.mep != Mep::Keine) {
            mep = QStringLiteral("<span class='schlecht'>unzulässig</span>");
        } else if (!ok && erg.mepMoeglich()) {
            mep = QStringLiteral("<i>möglich</i>");
        }

        const QString name = p.name.isEmpty() ? QStringLiteral("(ohne Namen)") : p.name;
        const auto b = [&](Bereich x) {
            return p.istUebernommen(x) ? QStringLiteral("<sup>B</sup>") : QString();
        };
        h += QStringLiteral("<tr><td class='r'>%1</td><td>%2</td><td><b>%3</b>%4</td><td class='r'>%5</td>")
                 .arg(nr)
                 .arg(esc(datumText(p.datum)), esc(name),
                      p.nummer.isEmpty() ? QString()
                                         : QStringLiteral("<br/><span class='klein'>%1</span>").arg(esc(p.nummer)),
                      zahl(erg.werte.teil1) + b(Bereich::Teil1));
        h += bereichZelle(erg.werte.projekt,
                          b(Bereich::Projekt)
                              + QStringLiteral("<br/><span class='klein'>%1 / %2</span>")
                                    .arg(p.punkte.doku)
                                    .arg(p.punkte.praesentation));
        h += bereichZelle(erg.werte.schrift1, b(Bereich::Schrift1));
        h += bereichZelle(erg.werte.schrift2, b(Bereich::Schrift2));
        h += bereichZelle(erg.werte.wiso, b(Bereich::Wiso));
        h += QStringLiteral("<td>%1</td>").arg(mep);
        h += QStringLiteral("<td class='r'>%1 (%2)</td><td class='r'><b>%3 (%4)</b></td>")
                 .arg(erg.teil2)
                 .arg(note(erg.teil2))
                 .arg(erg.gesamt)
                 .arg(note(erg.gesamt));
        h += QStringLiteral("<td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                 .arg(ok ? QStringLiteral("<span class='gut'>bestanden</span>")
                         : QStringLiteral("<span class='schlecht'><b>nicht bestanden</b></span>"),
                      kuerzelMit(p.pruefer, &PrueferEintrag::k1, kuerzel),
                      kuerzelMit(p.pruefer, &PrueferEintrag::k2, kuerzel),
                      kuerzelMit(p.pruefer, &PrueferEintrag::anwesend, kuerzel));
    }
    if (daten.eintraege.isEmpty())
        h += QStringLiteral("<tr><td colspan='15'>Keine Prüflingsdateien im Ordner.</td></tr>");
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
                        "Rot: unter 50 Punkten, fett: ungenügend. <sup>B</sup>: aus früherer Prüfung übernommen. Teil 2 und "
                        "Gesamt: Punkte (Note). K1/K2: Erst-/Zweitkorrektur; "
                        "Prüferkürzel in der Zusammenfassung.</p>");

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
        // Prüfer mit Kürzel und Einsätzen
        QStringList alle = kuerzel.keys();
        std::sort(alle.begin(), alle.end(), [&](const QString &a, const QString &b) {
            return QString::localeAwareCompare(kuerzel.value(a), kuerzel.value(b)) < 0;
        });
        if (!alle.isEmpty()) {
            h += QStringLiteral("<table class='liste' cellspacing='0'><tr><th>Kürzel</th><th>Prüfer</th>"
                                "<th class='r'>K1</th><th class='r'>K2</th><th class='r'>anwesend</th></tr>");
            for (const QString &k : alle)
                h += QStringLiteral("<tr><td><b>%1</b></td><td>%2</td><td class='r'>%3</td><td class='r'>%4</td>"
                                    "<td class='r'>%5</td></tr>")
                         .arg(esc(kuerzel.value(k)), esc(k))
                         .arg(anzahlK1.value(k))
                         .arg(anzahlK2.value(k))
                         .arg(anzahlAnwesend.value(k));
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

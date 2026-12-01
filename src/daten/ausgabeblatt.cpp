#include "ausgabeblatt.h"

#include <QDateTime>
#include <QLocale>
#include <QStringList>

namespace pihkx {

namespace {

QString esc(const QString &s) { return s.toHtmlEscaped(); }
QString esc(const std::string &s) { return QString::fromStdString(s).toHtmlEscaped(); }
QString zahl(int n) { return QString::number(n); }

QString notenWort(int punkte) { return QString::fromUtf8(notenText(noteAusPunkten(punkte))); }
QString notenZahl(int punkte) { return zahl(notenZiffer(noteAusPunkten(punkte))); }

// Quotient mit Komma und höchstens drei Nachkommastellen, z. B. 65,125;
// nicht abbrechende Brüche mit "…" (52,333…)
QString dezimal(int zaehler, int nenner)
{
    const long long tausendstel = static_cast<long long>(zaehler) * 1000 / nenner;
    const bool genau = static_cast<long long>(zaehler) * 1000 % nenner == 0;
    QString t = QString::number(tausendstel / 1000);
    long long rest = tausendstel % 1000;
    if (rest != 0 || !genau) {
        QString nach = QStringLiteral("%1").arg(rest, 3, 10, QLatin1Char('0'));
        while (genau && nach.endsWith(QLatin1Char('0')))
            nach.chop(1);
        t += QLatin1Char(',') + nach;
    }
    if (!genau)
        t += QStringLiteral("…");
    return t;
}

QString datumText(const QDate &d)
{
    return d.isValid() ? d.toString(QStringLiteral("dd.MM.yyyy")) : QString();
}

QString fachrichtungText(const Regelwerk &rw)
{
    return QString::fromStdString(rw.beruf) + QStringLiteral(", Fachrichtung ")
         + QString::fromStdString(rw.fachrichtung);
}

QString stil(double pt)
{
    const QLocale c = QLocale::c();
    auto g = [&](double f) { return c.toString(pt * f, 'f', 1) + QStringLiteral("pt"); };
    return QStringLiteral(
               "p.h1 { font-size: %1; font-weight: bold; margin-top: 6px; margin-bottom: 2px; }\n"
               "p.h2 { font-size: %2; font-weight: bold; margin-top: 7px; margin-bottom: 2px; }\n"
               "p { margin: 1px 0; }\n"
               "table.raster { border-collapse: collapse; border-color: #888; border-style: solid; }\n"
               "table.raster td, table.raster th { border-color: #888; border-style: solid; padding: 1px 4px; }\n"
               ".nw { white-space: nowrap; }\n"
               "th { background-color: #e8e8e8; text-align: left; font-weight: bold; }\n"
               "td.r { text-align: right; }\n"
               "td.c { text-align: center; }\n"
               "td.grau { background-color: #f2f2f2; }\n"
               ".klein { font-size: %3; color: #444; }\n"
               ".gut { color: #1f7a3f; font-weight: bold; }\n"
               ".schlecht { color: #b3261e; font-weight: bold; }\n")
        .arg(g(1.35), g(1.12), g(0.88));
}

QString anfang(double pt)
{
    return QStringLiteral("<html><head><style>%1</style></head>"
                          "<body style=\"font-family: 'Helvetica Neue', Arial, sans-serif; font-size: %2pt;\">")
        .arg(stil(pt), QLocale::c().toString(pt, 'f', 1));
}

// Kopf: Prüfling, Beruf, Ausschuss, Datum (beide Varianten)
QString kopf(const Pruefling &p, const Regelwerk &rw)
{
    QString h;
    h += QStringLiteral("<table width='100%' cellpadding='2'>");
    h += QStringLiteral("<tr><td width='15%'>Prüfling</td><td width='42%'><b>%1</b></td>"
                        "<td width='14%'>Nummer</td><td>%2</td></tr>")
             .arg(esc(p.name.isEmpty() ? QStringLiteral("–") : p.name),
                  esc(p.nummer.isEmpty() ? QStringLiteral("–") : p.nummer));
    h += QStringLiteral("<tr><td>Beruf</td><td>%1</td><td>Ausschuss</td><td>%2</td></tr>")
             .arg(esc(fachrichtungText(rw)), esc(p.ausschussName.isEmpty() ? QStringLiteral("–") : p.ausschussName));
    h += QStringLiteral("<tr><td>Datum</td><td>%1</td><td>Grundlage</td><td>%2</td></tr>")
             .arg(esc(datumText(p.datum)), esc(rw.quelle));
    h += QStringLiteral("</table>");
    return h;
}

QString fuss(const QString &programmVersion)
{
    return QStringLiteral("<p class='klein'>Erstellt mit PIHKX %1 am %2. Kein amtliches Dokument; "
                          "maßgeblich ist die Niederschrift der zuständigen Stelle.</p>")
        .arg(esc(programmVersion), QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm")));
}

QString notenschluessel()
{
    return QStringLiteral(
        "<p class='klein'>100–92 Punkte: 1 sehr gut · 91–81: 2 gut · 80–67: 3 befriedigend · "
        "66–50: 4 ausreichend · 49–30: 5 mangelhaft · 29–0: 6 ungenügend</p>");
}

QString kreuz(bool an) { return an ? QStringLiteral("☒") : QStringLiteral("☐"); }
QString haken(bool ok)
{
    return ok ? QStringLiteral("<span class='gut'>✓</span>") : QStringLiteral("<span class='schlecht'>✗</span>");
}

// Daten, die beide Varianten brauchen
struct Rechenweg {
    const Regelwerk *rw = nullptr;
    Ergebnis erg;
    int gT1 = 0, gProjekt = 0, gS1 = 0, gS2 = 0, gWiso = 0;   // Gewichte
    int summeT1 = 0;      // Teil 1 × Gewicht
    int summeT2 = 0;      // Teil 2: Bereiche × Gewicht
    int gewichtT2 = 0;    // Summe der Gewichte von Teil 2 (80)
    int projektSumme = 0; // Doku × gD + Präs × gP
    int projektNenner = 0;
    Mep mep = Mep::Keine; // eingerechnete MEP

    explicit Rechenweg(const Pruefling &p)
    {
        rw = Regelwerk::finde(p.regelwerk.toStdString());
        if (!rw)
            rw = &Regelwerk::standard();
        const Rechner r(*rw);
        erg = r.bewerte(p.punkte);
        gT1 = rw->info(Bereich::Teil1).gewicht;
        gProjekt = rw->info(Bereich::Projekt).gewicht;
        gS1 = rw->info(Bereich::Schrift1).gewicht;
        gS2 = rw->info(Bereich::Schrift2).gewicht;
        gWiso = rw->info(Bereich::Wiso).gewicht;
        const Bereichswerte &w = erg.werte;
        summeT1 = w.teil1 * gT1;
        summeT2 = w.projekt * gProjekt + w.schrift1 * gS1 + w.schrift2 * gS2 + w.wiso * gWiso;
        gewichtT2 = gProjekt + gS1 + gS2 + gWiso;
        projektSumme = p.punkte.doku * rw->gewichtDoku + p.punkte.praesentation * rw->gewichtPraesentation;
        projektNenner = rw->gewichtDoku + rw->gewichtPraesentation;
        mep = erg.mepAngewendet ? p.punkte.mep : Mep::Keine;
    }
};

// ---------------------------------------------------------------------
// Variante 1: im Stil der Niederschrift

QString niederschrift(const Pruefling &p, const QString &programmVersion, double pt)
{
    const Rechenweg rw(p);
    const Regelwerk &R = *rw.rw;
    const Eingabe &e = p.punkte;
    const Bereichswerte &w = rw.erg.werte;
    const int mG = R.mepGewichtSchriftlich, mM = R.mepGewichtMuendlich;

    QString h = anfang(pt);
    h += kopf(p, R);
    h += QStringLiteral("<p class='h1'>Abschlussprüfung Teil 2 – Berechnung wie in der Niederschrift</p>");

    // Teil 1
    h += QStringLiteral("<table class='raster' width='100%' cellspacing='0'>"
                        "<tr><th width='40%'>Teil 1 der Abschlussprüfung</th><th>Punkte</th><th></th>"
                        "<th>Faktor</th><th></th><th>Erg.</th><th></th><th></th><th>Punkte</th><th>Note</th></tr>");
    h += QStringLiteral("<tr><td>%1</td><td class='r'>%2</td><td class='c'>×</td><td class='r'>%3</td>"
                        "<td class='c'>=</td><td class='r'>%4</td><td></td><td></td>"
                        "<td class='r'>%2</td><td class='c'>%5</td></tr>")
             .arg(esc(R.info(Bereich::Teil1).name), zahl(w.teil1), zahl(rw.gT1), zahl(rw.summeT1), notenZahl(w.teil1));
    h += QStringLiteral("<tr><td class='grau'><b>Ergebnis Teil 1</b></td><td class='grau' colspan='4'>Summe Teil 1</td>"
                        "<td class='grau r'>%1</td><td class='grau c'>:</td><td class='grau r'>%2</td>"
                        "<td class='grau r'><b>%3</b></td><td class='grau c'><b>%4</b></td></tr></table>")
             .arg(zahl(rw.summeT1), zahl(rw.gT1), zahl(w.teil1), notenZahl(w.teil1));

    // Teil 2: schriftliche Bereiche
    h += QStringLiteral("<p class='h2'>Teil 2 der Abschlussprüfung</p>");
    h += QStringLiteral("<table class='raster' width='100%' cellspacing='0'>"
                        "<tr><th width='30%'>Prüfungsbereich</th><th>Punkte</th><th></th><th>MEpr</th>"
                        "<th>Erg.1</th><th></th><th>Erg.2</th><th></th><th>Erg.3</th><th>Punkte</th><th>Note</th></tr>");
    struct Zeile { Bereich b; Mep m; int roh; int wert; int gewicht; };
    const Zeile zeilen[] = {
        {Bereich::Schrift1, Mep::Schrift1, e.schrift1, w.schrift1, rw.gS1},
        {Bereich::Schrift2, Mep::Schrift2, e.schrift2, w.schrift2, rw.gS2},
        {Bereich::Wiso, Mep::Wiso, e.wiso, w.wiso, rw.gWiso},
    };
    for (const Zeile &z : zeilen) {
        const bool mitMep = rw.mep == z.m;
        const QString mepZelle = mitMep ? QStringLiteral("+ %1").arg(e.mepPunkte) : QStringLiteral("+");
        const QString erg1 = mitMep ? QStringLiteral("= %1").arg(z.roh * mG + e.mepPunkte * mM) : QStringLiteral("=");
        h += QStringLiteral("<tr><td>%1</td><td class='r'>%2</td><td class='c'>× %3</td><td class='r'>%4</td>"
                            "<td class='r'>%5</td><td class='c'>: %6</td><td class='r'>= %7</td><td class='c'>× %8</td>"
                            "<td class='r'>= %9</td><td class='r'><b>%10</b></td><td class='c'><b>%11</b></td></tr>")
                 .arg(esc(R.info(z.b).name), zahl(z.roh), zahl(mG), mepZelle, erg1, zahl(mG + mM), zahl(z.wert),
                      zahl(z.gewicht), zahl(z.wert * z.gewicht))
                 .arg(zahl(z.wert), notenZahl(z.wert));
    }
    h += QStringLiteral("</table>");

    // Projekt
    h += QStringLiteral("<p></p><table class='raster' width='100%' cellspacing='0'>");
    h += QStringLiteral("<tr><td width='30%'>Betriebliche Projektarbeit (Dokumentation)</td><td class='r'>%1</td>"
                        "<td class='c'>× %2</td><td class='r'>= %3</td><td colspan='4'></td></tr>")
             .arg(zahl(e.doku), zahl(R.gewichtDoku), zahl(e.doku * R.gewichtDoku));
    h += QStringLiteral("<tr><td>Präsentation und Fachgespräch</td><td class='r'>%1</td>"
                        "<td class='c'>× %2</td><td class='r'>= %3</td><td colspan='4'></td></tr>")
             .arg(zahl(e.praesentation), zahl(R.gewichtPraesentation), zahl(e.praesentation * R.gewichtPraesentation));
    h += QStringLiteral("<tr><td>%1</td><td colspan='2'>Summe %2 : %3</td><td class='r'>= %4</td>"
                        "<td class='c'>× %5</td><td class='r'>= %6</td><td class='r'><b>%4</b></td>"
                        "<td class='c'><b>%7</b></td></tr>")
             .arg(esc(R.info(Bereich::Projekt).name), zahl(rw.projektSumme), zahl(rw.projektNenner), zahl(w.projekt),
                  zahl(rw.gProjekt), zahl(w.projekt * rw.gProjekt), notenZahl(w.projekt));
    h += QStringLiteral("<tr><td class='grau'><b>Ergebnis Teil 2</b></td><td class='grau' colspan='4'>Summe Teil 2</td>"
                        "<td class='grau r'>%1 : %2</td><td class='grau r'><b>%3</b></td><td class='grau c'><b>%4</b></td></tr>")
             .arg(zahl(rw.summeT2), zahl(rw.gewichtT2), zahl(rw.erg.teil2), notenZahl(rw.erg.teil2));
    h += QStringLiteral("<tr><td class='grau'><b>Gesamtergebnis</b></td><td class='grau' colspan='4'>"
                        "(Summe Teil 1 %1 + Summe Teil 2 %2)</td><td class='grau r'>%3 : 100</td>"
                        "<td class='grau r'><b>%4</b></td><td class='grau c'><b>%5</b></td></tr></table>")
             .arg(zahl(rw.summeT1), zahl(rw.summeT2), zahl(rw.summeT1 + rw.summeT2), zahl(rw.erg.gesamt),
                  notenZahl(rw.erg.gesamt));

    h += QStringLiteral("<p class='klein'>Ohne mündliche Ergänzungsprüfung (MEpr) ist Erg.2 = Punkte. "
                        "Mit MEpr: (Punkte × %1 + MEpr) : %2, gerundet. Alle Teilungen werden kaufmännisch "
                        "auf ganze Punkte gerundet.</p>")
             .arg(mG).arg(mG + mM);
    if (e.mep != Mep::Keine && !rw.erg.mepAngewendet)
        h += QStringLiteral("<p class='schlecht'>Die eingetragene Ergänzungsprüfung ist nicht zulässig und wurde "
                            "nicht eingerechnet.</p>");

    // Bestehen
    const bool ok = rw.erg.bestehen.bestanden();
    h += QStringLiteral("<p>Die Abschlussprüfung ist bestanden, wenn die Prüfungsleistungen – auch unter "
                        "Berücksichtigung einer mündlichen Ergänzungsprüfung – im Gesamtergebnis von Teil 1 und "
                        "Teil 2 mit mindestens „ausreichend“, im Ergebnis von Teil 2 mit mindestens „ausreichend“, "
                        "in mindestens drei Prüfungsbereichen von Teil 2 mit mindestens „ausreichend“ und in "
                        "keinem Prüfungsbereich von Teil 2 mit „ungenügend“ bewertet worden sind.</p>");
    h += QStringLiteral("<p><b>%1 hat die Prüfung bestanden &nbsp;&nbsp;&nbsp; %2 hat die Prüfung nicht bestanden</b></p>")
             .arg(kreuz(ok), kreuz(!ok));

    // Unterschriften
    h += QStringLiteral("<p>Datum der Feststellung des Prüfungsergebnisses: %1</p>")
             .arg(p.datum.isValid() ? esc(datumText(p.datum)) : QStringLiteral("…………………………"));
    QStringList namen;
    for (const PrueferEintrag &pe : p.pruefer)
        if (pe.anwesend)
            namen << pe.name;
    while (namen.size() < 3)
        namen << QString();
    h += QStringLiteral("<p>Unterschriften des Prüfungsausschusses:</p><table width='100%' cellpadding='4'><tr>");
    for (int i = 0; i < namen.size(); ++i) {
        if (i > 0 && i % 3 == 0)
            h += QStringLiteral("</tr><tr>");
        h += QStringLiteral("<td width='33%'><br/><br/>………………………………………<br/><span class='klein'>%1</span></td>")
                 .arg(esc(namen[i]));
    }
    h += QStringLiteral("</tr></table>");
    h += notenschluessel();
    h += fuss(programmVersion);
    h += QStringLiteral("</body></html>");
    return h;
}

// ---------------------------------------------------------------------
// Variante 2: Übersicht

QString uebersicht(const Pruefling &p, const QString &programmVersion, double pt)
{
    const Rechenweg rw(p);
    const Regelwerk &R = *rw.rw;
    const Rechner rechner(R);
    const Eingabe &e = p.punkte;
    const Ergebnis &erg = rw.erg;
    const Bereichswerte &w = erg.werte;
    const bool ok = erg.bestehen.bestanden();

    QString h = anfang(pt);
    h += kopf(p, R);
    h += QStringLiteral("<p class='h1'>%1 – Gesamtergebnis %2 Punkte, Note %3 (%4)</p>")
             .arg(ok ? QStringLiteral("<span class='gut'>Bestanden</span>")
                     : QStringLiteral("<span class='schlecht'>Nicht bestanden</span>"),
                  zahl(erg.gesamt), notenZahl(erg.gesamt), esc(notenWort(erg.gesamt)));
    h += QStringLiteral("<p>Teil 2: %1 Punkte, Note %2 (%3)</p>")
             .arg(zahl(erg.teil2), notenZahl(erg.teil2), esc(notenWort(erg.teil2)));

    // Bereiche
    h += QStringLiteral("<p class='h2'>Prüfungsbereiche</p><table class='raster' width='100%' cellspacing='0'>"
                        "<tr><th width='38%'>Bereich</th><th width='10%' class='nw'>Gewicht</th><th width='18%' class='nw'>Eingabe</th>"
                        "<th width='9%' class='nw'>Punkte</th><th width='17%'>Note</th><th width='8%' class='nw'>≥ 50</th></tr>");
    auto bereichZeile = [&](Bereich b, const QString &eingabe, int wert, bool teil2) {
        const BereichInfo &bi = R.info(b);
        h += QStringLiteral("<tr><td>%1 %2</td><td class='r'>%3 %</td><td>%4</td><td class='r'><b>%5</b></td>"
                            "<td class='nw'>%6 %7</td><td class='c'>%8</td></tr>")
                 .arg(esc(bi.kurz), esc(bi.name), zahl(bi.gewicht), eingabe, zahl(wert), notenZahl(wert),
                      esc(notenWort(wert)), teil2 ? haken(istAusreichend(wert)) : QStringLiteral("–"));
    };
    auto mepText = [&](Mep m, int roh) {
        if (rw.mep == m)
            return QStringLiteral("%1, MEP %2").arg(roh).arg(e.mepPunkte);
        return zahl(roh);
    };
    bereichZeile(Bereich::Teil1, zahl(e.teil1), w.teil1, false);
    bereichZeile(Bereich::Projekt, QStringLiteral("Doku %1 · Präs. %2").arg(e.doku).arg(e.praesentation), w.projekt, true);
    bereichZeile(Bereich::Schrift1, mepText(Mep::Schrift1, e.schrift1), w.schrift1, true);
    bereichZeile(Bereich::Schrift2, mepText(Mep::Schrift2, e.schrift2), w.schrift2, true);
    bereichZeile(Bereich::Wiso, mepText(Mep::Wiso, e.wiso), w.wiso, true);
    h += QStringLiteral("</table>");

    // Bestehensregeln
    const Bestehen &b = erg.bestehen;
    int ausreichend = 0;
    for (int v : {w.projekt, w.schrift1, w.schrift2, w.wiso})
        ausreichend += istAusreichend(v) ? 1 : 0;
    h += QStringLiteral("<p class='h2'>Bestehensregeln (%1)</p><table cellpadding='2'>").arg(esc(R.quelle));
    h += QStringLiteral("<tr><td>%1</td><td>Gesamtergebnis mindestens ausreichend (%2 Punkte)</td></tr>")
             .arg(haken(b.gesamtAusreichend), zahl(erg.gesamt));
    h += QStringLiteral("<tr><td>%1</td><td>Ergebnis Teil 2 mindestens ausreichend (%2 Punkte)</td></tr>")
             .arg(haken(b.teil2Ausreichend), zahl(erg.teil2));
    h += QStringLiteral("<tr><td>%1</td><td>mindestens drei Bereiche von Teil 2 mindestens ausreichend (%2 von 4)</td></tr>")
             .arg(haken(b.dreiBereicheAusreichend), zahl(ausreichend));
    h += QStringLiteral("<tr><td>%1</td><td>kein Bereich von Teil 2 ungenügend</td></tr>").arg(haken(b.keinUngenuegend));
    h += QStringLiteral("</table>");

    // Rechenweg mit ungerundeten Zwischenwerten
    h += QStringLiteral("<p class='h2'>Rechenweg</p><table cellpadding='2'>");
    h += QStringLiteral("<tr><td>Projektarbeit</td><td>(%1 × %2 + %3 × %4) : %5 = %6 → <b>%7</b></td></tr>")
             .arg(zahl(e.doku), zahl(R.gewichtDoku), zahl(e.praesentation), zahl(R.gewichtPraesentation),
                  zahl(rw.projektNenner), dezimal(rw.projektSumme, rw.projektNenner), zahl(w.projekt));
    if (rw.mep != Mep::Keine) {
        const int roh = Rechner::rohwert(e, rw.mep);
        const int mG = R.mepGewichtSchriftlich, mM = R.mepGewichtMuendlich;
        h += QStringLiteral("<tr><td>Ergänzungsprüfung</td><td>(%1 × %2 + %3 × %4) : %5 = %6 → <b>%7</b></td></tr>")
                 .arg(zahl(roh), zahl(mG), zahl(e.mepPunkte), zahl(mM), zahl(mG + mM),
                      dezimal(roh * mG + e.mepPunkte * mM, mG + mM), zahl(rechner.mitMep(roh, e.mepPunkte)));
    }
    h += QStringLiteral("<tr><td>Teil 2</td><td>(%1 × %2 + %3 × %4 + %5 × %6 + %7 × %8) : %9 = %10 → <b>%11</b></td></tr>")
             .arg(zahl(w.projekt), zahl(rw.gProjekt), zahl(w.schrift1), zahl(rw.gS1), zahl(w.schrift2), zahl(rw.gS2),
                  zahl(w.wiso), zahl(rw.gWiso), zahl(rw.gewichtT2))
             .arg(dezimal(rw.summeT2, rw.gewichtT2), zahl(erg.teil2));
    h += QStringLiteral("<tr><td>Gesamt</td><td>(%1 × %2 + %3) : 100 = %4 → <b>%5</b></td></tr>")
             .arg(zahl(w.teil1), zahl(rw.gT1), zahl(rw.summeT2), dezimal(rw.summeT1 + rw.summeT2, 100), zahl(erg.gesamt));
    h += QStringLiteral("</table><p class='klein'>Gerundet wird kaufmännisch auf ganze Punkte; das Gesamtergebnis "
                        "wird aus den gewichteten Bereichen berechnet, nicht aus dem gerundeten Ergebnis von Teil 2.</p>");

    // Ergänzungsprüfung und Simulation
    h += QStringLiteral("<p class='h2'>Ergänzungsprüfung und Simulation</p>");
    if (e.mep != Mep::Keine && !erg.mepAngewendet)
        h += QStringLiteral("<p class='schlecht'>Die eingetragene Ergänzungsprüfung ist nicht zulässig und wurde nicht "
                            "eingerechnet.</p>");
    if (rw.mep != Mep::Keine) {
        h += QStringLiteral("<p>Ergänzungsprüfung in %1 eingerechnet.</p>")
                 .arg(esc(R.info(static_cast<Bereich>(static_cast<int>(rw.mep) + 1)).name));
    } else if (erg.mepMoeglich()) {
        QStringList moeglich;
        for (Mep m : AlleMep) {
            if (!erg.mepZulaessig[static_cast<int>(m) - 1])
                continue;
            const int ab = Rechner::bestandenAb(rechner.simuliereMep(e, m));
            moeglich << QStringLiteral("%1 (bestanden ab %2 Punkten in der MEP)")
                            .arg(esc(R.info(static_cast<Bereich>(static_cast<int>(m) + 1)).name))
                            .arg(ab);
        }
        h += QStringLiteral("<p>Eine Ergänzungsprüfung ist zulässig in: %1.</p>").arg(moeglich.join(QStringLiteral("; ")));
    } else if (!ok) {
        h += QStringLiteral("<p>Eine Ergänzungsprüfung ist nicht zulässig oder kann das Bestehen nicht mehr bewirken.</p>");
    }
    const int abPraes = Rechner::bestandenAb(rechner.simulierePraesentation(e));
    if (abPraes < 0)
        h += QStringLiteral("<p>Präsentation und Fachgespräch: Bei den übrigen Punkten ist die Prüfung mit keinem "
                            "Ergebnis zu bestehen.</p>");
    else
        h += QStringLiteral("<p>Präsentation und Fachgespräch: Bei den übrigen Punkten bestanden ab %1 Punkten.</p>")
                 .arg(abPraes);

    // Prüfer
    if (!p.pruefer.isEmpty()) {
        h += QStringLiteral("<p class='h2'>Prüfungsausschuss %1</p><table class='raster' cellspacing='0'>"
                            "<tr><th>Prüfer</th><th>Erstkorrektur</th><th>Zweitkorrektur</th><th>anwesend</th></tr>")
                 .arg(esc(p.ausschussName));
        for (const PrueferEintrag &pe : p.pruefer)
            h += QStringLiteral("<tr><td>%1</td><td class='c'>%2</td><td class='c'>%3</td><td class='c'>%4</td></tr>")
                     .arg(esc(pe.name), pe.k1 ? QStringLiteral("✓") : QString(), pe.k2 ? QStringLiteral("✓") : QString(),
                          pe.anwesend ? QStringLiteral("✓") : QString());
        h += QStringLiteral("</table>");
    }
    h += notenschluessel();
    h += fuss(programmVersion);
    h += QStringLiteral("</body></html>");
    return h;
}

} // namespace

QString ausgabeblattHtml(AusgabeblattArt art, const Pruefling &p, const QString &programmVersion, double schriftPt)
{
    return art == AusgabeblattArt::Niederschrift ? niederschrift(p, programmVersion, schriftPt)
                                                 : uebersicht(p, programmVersion, schriftPt);
}

QString ausgabeblattDateiname(AusgabeblattArt art, const Pruefling &p)
{
    QString basis = p.dateinamenVorschlag();
    if (basis.endsWith(QLatin1String(".json")))
        basis.chop(5);
    return basis + (art == AusgabeblattArt::Niederschrift ? QStringLiteral("_Niederschrift.pdf")
                                                          : QStringLiteral("_Uebersicht.pdf"));
}

} // namespace pihkx

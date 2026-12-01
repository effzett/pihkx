#include "ausgabeblatt.h"

#include <QDateTime>
#include <QLocale>
#include <QStringList>
#include <QVector>
#include <utility>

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
               "table.raster th { text-align: left; }\n"
               "th { background-color: #e8e8e8; font-weight: bold; white-space: nowrap; }\n"
               "td.r { text-align: right; }\n"
               "td.c { text-align: center; }\n"
               "td.grau { background-color: #f2f2f2; }\n"
               "table.nieder td, table.nieder th { padding: 3px 2px; }\n"
               "table.nieder th { background-color: #e8e8e8; }\n"
               "th.r { text-align: right; }\n"
               "th.c { text-align: center; }\n"
               "td.bz { padding-left: 4px; padding-right: 6px; }\n"
               "td.op { text-align: center; color: #555; padding: 3px 1px; }\n"
               "td.l { text-align: left; }\n"
               "td.abschnitt { padding-top: 8px; padding-bottom: 2px; border-bottom: 1px solid #888; }\n"
               ".klein { font-size: %3; color: #444; }\n"
               "td.hand, span.hand { background-color: #fbd9d9; }\n"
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
        erg = r.bewerte(p.rechenEingabe());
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

    // Eine einzige Tabelle mit festem Spaltenraster: jede Rechenoperation (×, +, =, :)
    // hat ihre eigene schmale Spalte, Zahlen stehen rechtsbündig daneben. So fluchten
    // alle Zeichen über alle Zeilen hinweg.
    //   0 Punkte | 1 × | 2 Faktor | 3 + | 4 MEpr | 5 = | 6 Erg.1 | 7 : | 8 Teiler |
    //   9 = | 10 Erg.2 | 11 × | 12 Faktor | 13 = | 14 Erg.3 | 15 Punkte | 16 Note
    constexpr int Spalten = 18;   // 17: B (übernommen)
    struct Zelle { QString text; int span = 1; bool hand = false; };   // hand: in der Niederschrift handschriftlich
    auto zeile = [&](const QString &bereich, const QVector<std::pair<int, Zelle>> &zellen, bool summe,
                     bool fettBereich = false) {
        QString cls = summe ? QStringLiteral(" grau") : QString();
        QString z = QStringLiteral("<tr><td class='bz%1'>%2%3%4</td>")
                        .arg(cls, fettBereich ? QStringLiteral("<b>") : QString(), esc(bereich),
                             fettBereich ? QStringLiteral("</b>") : QString());
        int spalte = 0;
        for (const auto &[pos, zelle] : zellen) {
            for (; spalte < pos; ++spalte)
                z += QStringLiteral("<td class='op%1'></td>").arg(cls);
            const bool op = zelle.text.size() == 1 && QStringLiteral("×+=:").contains(zelle.text);
            const bool ergebnis = pos == 15 || pos == 16;
            QString klasse = op ? QStringLiteral("op") : (zelle.span > 1 ? QStringLiteral("l") : QStringLiteral("r"));
            if (pos >= 16)
                klasse = QStringLiteral("c");
            const QString inhalt = ergebnis ? QStringLiteral("<b>%1</b>").arg(zelle.text) : zelle.text;
            z += QStringLiteral("<td class='%1%2'%3>%4</td>")
                     .arg(klasse, zelle.hand ? QStringLiteral(" hand") : cls,
                          zelle.span > 1 ? QStringLiteral(" colspan='%1'").arg(zelle.span) : QString(), inhalt);
            spalte = pos + zelle.span;
        }
        for (; spalte < Spalten; ++spalte)
            z += QStringLiteral("<td class='op%1'></td>").arg(cls);
        return z + QStringLiteral("</tr>");
    };
    auto abschnitt = [&](const QString &titel) {
        return QStringLiteral("<tr><td class='abschnitt' colspan='%1'><b>%2</b></td></tr>")
            .arg(Spalten + 1)
            .arg(esc(titel));
    };
    // Übernommene Bereiche (Wiederholungsprüfung) druckt die IHK vor: nicht rot, Spalte B = X
    auto ue = [&](Bereich b) { return p.istUebernommen(b); };
    auto bSpalte = [&](Bereich b) { return std::pair<int, Zelle>{17, Zelle{ue(b) ? QStringLiteral("X") : QString()}}; };
    const bool projektNeu = !ue(Bereich::Projekt);
    // Summen sind handschriftlich, wenn die Projektarbeit neu bewertet wurde oder eine MEP dazukam
    const bool summenHand = projektNeu || rw.mep != Mep::Keine;
    auto hand = [](const QString &t, int span = 1, bool an = true) { return Zelle{t, span, an}; };
    const QString X = QStringLiteral("×"), P = QStringLiteral("+"), G = QStringLiteral("="), D = QStringLiteral(":");

    h += QStringLiteral("<table class='nieder' width='100%' cellspacing='0' cellpadding='0'>");
    {
        // Kopfzeile mit festen Spaltenbreiten (Operatorspalten schmal)
        struct Kopf { const char *text; int breite; const char *ausr; };
        const Kopf koepfe[] = {
            {"Prüfungsbereich", 26, "left"}, {"Punkte", 7, "right"}, {"", 2, "center"}, {"", 4, "right"},
            {"", 2, "center"}, {"MEpr", 6, "right"}, {"", 2, "center"}, {"Erg.1", 6, "right"},
            {"", 2, "center"}, {"", 4, "right"}, {"", 2, "center"}, {"Erg.2", 6, "right"},
            {"", 2, "center"}, {"", 4, "right"}, {"", 2, "center"}, {"Erg.3", 6, "right"},
            {"Punkte", 7, "right"}, {"Note", 5, "center"}, {"B", 4, "center"},
        };
        h += QStringLiteral("<tr>");
        for (const Kopf &k : koepfe)
            h += QStringLiteral("<th width='%1%' align='%2'>%3</th>")
                     .arg(k.breite)
                     .arg(QLatin1String(k.ausr), QString::fromUtf8(k.text));
        h += QStringLiteral("</tr>");
    }

    // Teil 1
    h += abschnitt(QStringLiteral("Teil 1 der Abschlussprüfung"));
    h += zeile(QString::fromStdString(R.info(Bereich::Teil1).name),
               {{0, {zahl(w.teil1)}}, {1, {X}}, {2, {zahl(rw.gT1)}}, {5, {G}}, {6, {zahl(rw.summeT1)}},
                {15, {zahl(w.teil1)}}, {16, {notenZahl(w.teil1)}}, bSpalte(Bereich::Teil1)},
               false);
    h += zeile(QStringLiteral("Ergebnis Teil 1"),
               {{0, {QStringLiteral("Summe Teil 1"), 5}}, {6, {zahl(rw.summeT1)}}, {7, {D}}, {8, {zahl(rw.gT1)}},
                {15, {zahl(w.teil1)}}, {16, {notenZahl(w.teil1)}}},
               true, true);

    // Teil 2: schriftliche Bereiche
    h += abschnitt(QStringLiteral("Teil 2 der Abschlussprüfung"));
    struct Schriftlich { Bereich b; Mep m; int roh; int wert; int gewicht; };
    const Schriftlich schriftlich[] = {
        {Bereich::Schrift1, Mep::Schrift1, e.schrift1, w.schrift1, rw.gS1},
        {Bereich::Schrift2, Mep::Schrift2, e.schrift2, w.schrift2, rw.gS2},
        {Bereich::Wiso, Mep::Wiso, e.wiso, w.wiso, rw.gWiso},
    };
    for (const Schriftlich &z : schriftlich) {
        const bool mitMep = rw.mep == z.m;
        h += zeile(QString::fromStdString(R.info(z.b).name),
                   {{0, {zahl(z.roh)}}, {1, {X}}, {2, {zahl(mG)}}, {3, {P}},
                    {4, {mitMep ? zahl(e.mepPunkte) : QString(), 1, mitMep}}, {5, {G}},
                    {6, {mitMep ? zahl(z.roh * mG + e.mepPunkte * mM) : QString(), 1, mitMep}}, {7, {D}},
                    {8, {zahl(mG + mM)}}, {9, {G}}, {10, {zahl(z.wert), 1, mitMep}}, {11, {X}},
                    {12, {zahl(z.gewicht)}}, {13, {G}}, {14, {zahl(z.wert * z.gewicht), 1, mitMep}},
                    {15, {zahl(z.wert), 1, mitMep}}, {16, {notenZahl(z.wert), 1, mitMep}}, bSpalte(z.b)},
                   false);
    }

    // Projekt
    h += zeile(QStringLiteral("Betriebliche Projektarbeit (Dokumentation)"),
               {{0, hand(zahl(e.doku), 1, projektNeu)}, {1, {X}}, {2, {zahl(R.gewichtDoku)}}, {5, {G}},
                {6, hand(zahl(e.doku * R.gewichtDoku), 1, projektNeu)}},
               false);
    h += zeile(QStringLiteral("Präsentation und Fachgespräch"),
               {{0, hand(zahl(e.praesentation), 1, projektNeu)}, {1, {X}}, {2, {zahl(R.gewichtPraesentation)}},
                {5, {G}}, {6, hand(zahl(e.praesentation * R.gewichtPraesentation), 1, projektNeu)}},
               false);
    h += zeile(QString::fromStdString(R.info(Bereich::Projekt).name),
               {{0, {QStringLiteral("Summe"), 5}}, {6, hand(zahl(rw.projektSumme), 1, projektNeu)}, {7, {D}},
                {8, {zahl(rw.projektNenner)}}, {9, {G}}, {10, hand(zahl(w.projekt), 1, projektNeu)}, {11, {X}},
                {12, {zahl(rw.gProjekt)}}, {13, {G}}, {14, hand(zahl(w.projekt * rw.gProjekt), 1, projektNeu)},
                {15, {zahl(w.projekt)}}, {16, {notenZahl(w.projekt)}}, bSpalte(Bereich::Projekt)},
               false);

    // Summen
    h += zeile(QStringLiteral("Ergebnis Teil 2"),
               {{0, {QStringLiteral("Summe Teil 2"), 5}}, {6, hand(zahl(rw.summeT2), 1, summenHand)}, {7, {D}},
                {8, {zahl(rw.gewichtT2)}}, {15, hand(zahl(rw.erg.teil2), 1, summenHand)},
                {16, hand(notenZahl(rw.erg.teil2), 1, summenHand)}},
               true, true);
    h += zeile(QStringLiteral("Gesamtergebnis"),
               {{0, {(summenHand ? QStringLiteral("(Summe Teil 1 %1 + Summe Teil 2 <span class='hand'>&nbsp;%2&nbsp;</span>) : 100")
                                 : QStringLiteral("(Summe Teil 1 %1 + Summe Teil 2 %2) : 100"))
                         .arg(rw.summeT1)
                         .arg(rw.summeT2),
                     15}},
                {15, hand(zahl(rw.erg.gesamt), 1, summenHand)}, {16, hand(notenZahl(rw.erg.gesamt), 1, summenHand)}},
               true, true);
    h += QStringLiteral("</table>");

    h += QStringLiteral("<p class='klein'><span class='hand'>&nbsp;Rot hinterlegt&nbsp;</span>: Werte, die in der "
                        "Niederschrift von Hand eingetragen werden (bei einer Ergänzungsprüfung auch deren Zeile). "
                        "B: aus einer früheren Prüfung übernommen (Wiederholungsprüfung).</p>");
    h += QStringLiteral("<p class='klein'>Ohne mündliche Ergänzungsprüfung (MEpr) ist Erg.2 = Punkte. "
                        "Mit MEpr: (Punkte × %1 + MEpr) : %2, gerundet. Alle Teilungen werden kaufmännisch "
                        "auf ganze Punkte gerundet.</p>")
             .arg(mG).arg(mG + mM);
    if (p.mepOffen)
        h += QStringLiteral("<p class='klein'><b>Ergänzungsprüfung geplant</b>, Punkte noch offen – nicht "
                            "eingerechnet.</p>");
    else if (e.mep != Mep::Keine && !rw.erg.mepAngewendet)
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
    auto bereichZeile = [&](Bereich b, QString eingabe, int wert, bool teil2) {
        const BereichInfo &bi = R.info(b);
        if (p.istUebernommen(b))
            eingabe += QStringLiteral(" <i>(übernommen)</i>");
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
    if (p.mepOffen)
        h += QStringLiteral("<p><b>Ergänzungsprüfung geplant</b> in %1, Punkte noch offen – noch nicht "
                            "eingerechnet.</p>")
                 .arg(esc(R.info(static_cast<Bereich>(static_cast<int>(e.mep) + 1)).name));
    else if (e.mep != Mep::Keine && !erg.mepAngewendet)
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
    // Nur Prüfer mit Rolle (Erst-/Zweitkorrektur) oder anwesend; die übrigen
    // Ausschussmitglieder haben mit dieser Prüfung nichts zu tun.
    QList<PrueferEintrag> beteiligt;
    for (const PrueferEintrag &pe : p.pruefer)
        if (pe.k1 || pe.k2 || pe.anwesend)
            beteiligt.append(pe);
    if (!beteiligt.isEmpty()) {
        h += QStringLiteral("<p class='h2'>Prüfungsausschuss %1</p><table class='raster' cellspacing='0'>"
                            "<tr><th>Prüfer</th><th>Erstkorrektur</th><th>Zweitkorrektur</th><th>anwesend</th></tr>")
                 .arg(esc(p.ausschussName));
        for (const PrueferEintrag &pe : beteiligt)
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

QString ausgabeblattDateiname(AusgabeblattArt art, const Pruefling &p, const Dateinamensmuster &muster)
{
    QString basis = muster.dateiname(p);
    if (basis.endsWith(QLatin1String(".json")))
        basis.chop(5);
    return basis + (art == AusgabeblattArt::Niederschrift ? QStringLiteral("_Niederschrift.pdf")
                                                          : QStringLiteral("_Uebersicht.pdf"));
}

} // namespace pihkx

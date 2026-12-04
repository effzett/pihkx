// Tests für Prüferliste, Prüflingsdatei und Besetzungsprüfung
#include "mini_test.h"
#include "ausgabeblatt.h"
#include "bericht.h"
#include "einstellungen.h"
#include "sitzung.h"
#include "pruefer.h"
#include "pruefling.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>

using namespace pihkx;

static void schreibe(const QString &pfad, const QByteArray &inhalt)
{
    QFile f(pfad);
    f.open(QIODevice::WriteOnly);
    f.write(inhalt);
}

static void testPrueferListe(const QString &dir)
{
    PrueferListe l;
    Pruefer &a = l.neuerPruefer(QString::fromUtf8("Zoë Müller / IT\\Leitung \"Chefin\""));
    a.gruppe = Gruppe::Arbeitgeber;
    a.telefonFirma = "0511 123";
    a.telefonPrivat = "0170 999";
    const QString idA = a.id;
    const QString idB = l.neuerPruefer("Anton Berg").id;   // bewusst nach Zoë: Reihenfolge muss bleiben
    const QString idC = l.neuerPruefer("Carla Diaz").id;
    Ausschuss &aus = l.neuerAusschuss("FIAE 2", "FIAE-2020");
    aus.mitglieder = {idC, idA, idB};
    l.neuerAusschuss("FISI 1", "FISI-2020").mitglieder = {idB};

    const QString pfad = dir + "/unter/ordner/pruefer.json";
    QString fehler;
    CHECK(l.speichern(pfad, &fehler));

    PrueferListe g;
    CHECK(g.laden(pfad, &fehler));
    CHECK_EQ(g.pruefer.size(), 3);
    CHECK(g.pruefer[0].name == QString::fromUtf8("Zoë Müller / IT\\Leitung \"Chefin\""));
    CHECK(g.pruefer[1].name == "Anton Berg");
    CHECK(g.pruefer[0].gruppe == Gruppe::Arbeitgeber);
    CHECK(g.pruefer[0].telefonPrivat == "0170 999");
    CHECK_EQ(g.ausschuesse.size(), 2);
    CHECK((g.ausschuesse[0].mitglieder == QStringList{idC, idA, idB}));
    CHECK_EQ(g.ausschuesseFuer("FIAE-2020").size(), 1);
    CHECK_EQ(g.ausschuesseMitPruefer(idB).size(), 2);

    g.entfernePruefer(idB);
    CHECK_EQ(g.pruefer.size(), 2);
    CHECK((g.ausschuesse[0].mitglieder == QStringList{idC, idA}));
    CHECK(g.ausschuesse[1].mitglieder.isEmpty());

    // fehlende Datei: kein Fehler, leere Liste
    PrueferListe leer;
    CHECK(leer.laden(dir + "/gibtsnicht.json", &fehler));
    CHECK(leer.pruefer.isEmpty());

    // kaputte Datei: Fehler mit Meldung
    schreibe(dir + "/kaputt.json", "{ \"format\": ");
    fehler.clear();
    CHECK(!leer.laden(dir + "/kaputt.json", &fehler));
    CHECK(!fehler.isEmpty());

    // fremdes Format
    schreibe(dir + "/fremd.json", "{\"format\":\"etwas\"}");
    CHECK(!leer.laden(dir + "/fremd.json", &fehler));
}

static Pruefling beispiel()
{
    Pruefling p;
    p.regelwerk = "FISI-2020";
    p.name = QString::fromUtf8("Jörg Groß");
    p.nummer = "123456789";
    p.datum = QDate(2026, 11, 24);
    p.punkte.teil1 = 50; p.punkte.doku = 55; p.punkte.praesentation = 55;
    p.punkte.schrift1 = 45; p.punkte.schrift2 = 40; p.punkte.wiso = 55;
    p.punkte.mep = Mep::Schrift1; p.punkte.mepPunkte = 59;
    p.ausschussId = "a1";
    p.ausschussName = "FISI 1";
    p.pruefer = {{"p1", "Anna", true, false, true}, {"p2", "Bernd", false, true, true},
                 {"p3", "Carla", false, false, true}, {"p4", "Dieter", false, false, false}};
    p.pruefungszeitSekunden = 900;
    return p;
}

static void testPruefling(const QString &dir)
{
    const Pruefling p = beispiel();
    const QString pfad = dir + "/" + p.dateinamenVorschlag();
    CHECK(p.dateinamenVorschlag() == QString::fromUtf8("Jörg_Groß_20261124_123456789.json"));
    QString fehler;
    CHECK(p.speichern(pfad, "0.1.0", &fehler));

    Pruefling g;
    CHECK(Pruefling::laden(pfad, g, &fehler));
    CHECK(g.regelwerk == "FISI-2020");
    CHECK(g.name == p.name);
    CHECK(g.datum == QDate(2026, 11, 24));
    CHECK_EQ(g.punkte.schrift2, 40);
    CHECK(g.punkte.mep == Mep::Schrift1);
    CHECK_EQ(g.punkte.mepPunkte, 59);
    CHECK_EQ(g.pruefer.size(), 3);   // Dieter war nicht beteiligt
    CHECK(g.pruefer[0].k1 && g.pruefer[0].anwesend && !g.pruefer[0].k2);
    CHECK_EQ(g.pruefungszeitSekunden, 900);

    // Ergebnisse werden nicht gespeichert
    QFile f(pfad);
    f.open(QIODevice::ReadOnly);
    const QByteArray roh = f.readAll();
    CHECK(!roh.contains("gesamt"));
    CHECK(roh.contains("\"datum\": \"2026-11-24\""));

    // Fehlerfälle
    QJsonObject o = p.toJson("0.1.0");
    QJsonObject pk = o["punkte"].toObject();
    pk["teil1"] = 101;
    o["punkte"] = pk;
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    o = p.toJson("0.1.0");
    pk = o["punkte"].toObject();
    pk["teil1"] = "50";
    o["punkte"] = pk;
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    o = p.toJson("0.1.0");
    o["regelwerk"] = "XYZ";
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    o = p.toJson("0.1.0");
    o["datum"] = "24.11.2026";
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    o = p.toJson("0.1.0");
    o["version"] = 99;
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    o = p.toJson("0.1.0");
    o["mep"] = QJsonObject{{"bereich", "teil1"}, {"punkte", 10}};
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    fehler.clear();
    CHECK(!Pruefling::laden(dir + "/fehlt.json", g, &fehler));
    CHECK(!fehler.isEmpty());

    // ohne MEP
    Pruefling ohne = beispiel();
    ohne.punkte.mep = Mep::Keine;
    CHECK(Pruefling::fromJson(ohne.toJson("0.1.0"), g, &fehler));
    CHECK(g.punkte.mep == Mep::Keine);
}

static void testBesetzung()
{
    QList<PrueferEintrag> ok = {{"1", "A", true, false, true}, {"2", "B", false, true, true}, {"3", "C", false, false, true}};
    CHECK(pruefeBesetzung(ok).inOrdnung());

    QList<PrueferEintrag> l = ok;
    l[2].anwesend = false;
    CHECK(!pruefeBesetzung(l).fehler.isEmpty());   // < 3 anwesend

    l = ok;
    l[2].k1 = true;
    CHECK(!pruefeBesetzung(l).fehler.isEmpty());   // 2 Erstkorrektoren

    l = ok;
    l[0].k2 = true;
    l[1].k2 = false;
    CHECK(!pruefeBesetzung(l).fehler.isEmpty());   // A ist K1 und K2

    l = ok;
    l.append({"4", "D", false, false, true});
    l[0].anwesend = false;
    const auto b = pruefeBesetzung(l);
    CHECK(b.fehler.isEmpty());
    CHECK_EQ(b.hinweise.size(), 1);               // Korrektor nicht anwesend

    CHECK(!pruefeBesetzung({}).fehler.isEmpty());
}

static void testAusgabeblatt()
{
    using namespace pihkx;
    Pruefling p;
    p.name = QStringLiteral("Erika <Test>");
    p.nummer = QStringLiteral("1");
    p.datum = QDate(2026, 1, 29);
    p.punkte = Eingabe{50, 73, 74, 39, 37, 60, Mep::Schrift2, 83};
    const QString n = ausgabeblattHtml(AusgabeblattArt::Niederschrift, p, QStringLiteral("x"));
    CHECK(n.contains(QStringLiteral("Erika &lt;Test&gt;")));          // HTML maskiert
    CHECK(n.contains(QStringLiteral(">157<")));                         // 37 × 2 + 83
    CHECK(n.contains(QStringLiteral(">5210<")) && n.contains(QStringLiteral(">80<")));
    CHECK(n.contains(QStringLiteral("(Summe Teil 1 1000 + Summe Teil 2 <span class='hand'>&nbsp;5210&nbsp;</span>) : 100")));
    CHECK(n.count(QStringLiteral("hand")) >= 12);   // handschriftliche Felder markiert
    CHECK(n.contains(QStringLiteral(">7350<")));
    CHECK(n.contains(QStringLiteral("☒ hat die Prüfung bestanden")));
    const QString u = ausgabeblattHtml(AusgabeblattArt::Uebersicht, p, QStringLiteral("x"));
    CHECK(u.contains(QStringLiteral("Bestanden")));
    CHECK(u.contains(QStringLiteral("52,333…")));
    CHECK(u.contains(QStringLiteral("= 65,125")));
    CHECK(u.contains(QStringLiteral("= 62,1 ")));
    CHECK(u.contains(QStringLiteral("bestanden ab 26 Punkten")));
    CHECK(ausgabeblattDateiname(AusgabeblattArt::Uebersicht, p).endsWith(QStringLiteral("_Uebersicht.pdf")));

    // Übersicht: nur Prüfer mit Rolle oder anwesend
    p.pruefer = {{QStringLiteral("a"), QStringLiteral("Korrektorin Eins"), true, false, false},
                 {QStringLiteral("b"), QStringLiteral("Anwesend Zwei"), false, false, true},
                 {QStringLiteral("c"), QStringLiteral("Unbeteiligt Drei"), false, false, false}};
    const QString up = ausgabeblattHtml(AusgabeblattArt::Uebersicht, p, QStringLiteral("x"));
    CHECK(up.contains(QStringLiteral("Korrektorin Eins")));
    CHECK(up.contains(QStringLiteral("Anwesend Zwei")));
    CHECK(!up.contains(QStringLiteral("Unbeteiligt Drei")));
    p.pruefer.clear();

    // MEP noch offen: zulässige Bereiche mit Grenze
    p.punkte = Eingabe{50, 55, 55, 45, 40, 55, Mep::Keine, 0};
    const QString o = ausgabeblattHtml(AusgabeblattArt::Uebersicht, p, QStringLiteral("x"));
    CHECK(o.contains(QStringLiteral("Nicht bestanden")));
    CHECK(o.contains(QStringLiteral("bestanden ab 59 Punkten in der MEP")));
    CHECK(o.contains(QStringLiteral("bestanden ab 69 Punkten in der MEP")));
    const QString on = ausgabeblattHtml(AusgabeblattArt::Niederschrift, p, QStringLiteral("x"));
    CHECK(on.contains(QStringLiteral("☒ hat die Prüfung nicht bestanden")));
}

static void testBericht(const QString &dir)
{
    using namespace pihkx;
    const QString ordner = dir + QStringLiteral("/bericht");
    QDir().mkpath(ordner);
    auto lege = [&](const QString &name, const QDate &datum, const Eingabe &e) {
        Pruefling p;
        p.name = name;
        p.datum = datum;
        p.punkte = e;
        p.pruefer = {{QStringLiteral("a"), QStringLiteral("Erst Korrektor"), true, false, true},
                     {QStringLiteral("b"), QStringLiteral("Zweit Korrektor"), false, true, true}};
        QString fehler;
        CHECK(p.speichern(ordner + QLatin1Char('/') + name + QStringLiteral(".json"), QStringLiteral("x"), &fehler));
    };
    lege(QStringLiteral("Zora"), QDate(2026, 1, 29), Eingabe{85, 79, 77, 80, 91, 75, Mep::Keine, 0});
    lege(QStringLiteral("Anton"), QDate(2026, 1, 29), Eingabe{29, 77, 67, 26, 15, 47, Mep::Keine, 0});
    lege(QStringLiteral("Berta"), QDate(2026, 1, 28), Eingabe{50, 73, 74, 39, 37, 60, Mep::Schrift2, 83});
    schreibe(ordner + QStringLiteral("/fremd.json"), "{\"x\": 1}");
    schreibe(ordner + QStringLiteral("/notiz.txt"), "keine json");

    const BerichtDaten d = ladeBerichtsordner(ordner);
    CHECK_EQ(d.eintraege.size(), 3);
    CHECK_EQ(d.uebersprungen.size(), 1);
    if (d.eintraege.size() == 3) {   // nach Datum, dann Name
        CHECK(d.eintraege[0].pruefling.name == QStringLiteral("Berta"));
        CHECK(d.eintraege[1].pruefling.name == QStringLiteral("Anton"));
        CHECK(d.eintraege[2].pruefling.name == QStringLiteral("Zora"));
        CHECK_EQ(d.eintraege[0].ergebnis.gesamt, 62);
    }
    const QString h = berichtHtml(d, QStringLiteral("x"));
    CHECK(h.contains(QStringLiteral("28.01.2026 – 29.01.2026")));
    CHECK(h.contains(QStringLiteral("T23: 83")));
    CHECK(h.contains(QStringLiteral("fremd.json")));
    CHECK(h.contains(QStringLiteral("<thead>")));
    CHECK(h.contains(QStringLiteral("<b>T22</b> Konzeption und Administration von IT-Systemen")));
    CHECK(h.contains(QStringLiteral("<td>EK, ZK</td>")));   // anwesend als Kürzel
    CHECK(h.contains(QStringLiteral("<td><b>EK</b></td><td>Erst Korrektor</td>")));
    CHECK(berichtDateiname(d) == QStringLiteral("Bericht_20260128.pdf"));

    // gleiche Kürzel werden über den Nachnamen unterschieden
    BerichtDaten zwei = d;
    zwei.eintraege[0].pruefling.pruefer = {{QStringLiteral("x"), QStringLiteral("Frank Zimmermann"), true, false, true},
                                           {QStringLiteral("y"), QStringLiteral("Fritz Zander"), false, true, true}};
    const QString hz = berichtHtml(zwei, QStringLiteral("x"));
    CHECK(hz.contains(QStringLiteral("<td>FZi, FZa</td>")));
}

static void testEinstellungen(const QString &dir)
{
    using namespace pihkx;
    Pruefling p;
    p.name = QString::fromUtf8("  Jörg  Groß ");
    p.nummer = QStringLiteral("12 34");
    p.datum = QDate(2026, 11, 24);

    Dateinamensmuster m;   // Standard wie bisher
    CHECK(m.dateiname(p) == QString::fromUtf8("Jörg_Groß_20261124_1234.json"));
    CHECK(p.dateinamenVorschlag() == m.dateiname(p));

    m.teile[0] = Dateinamensmuster::Teil::Datum;
    m.teile[1] = Dateinamensmuster::Teil::Nummer;
    m.teile[2] = Dateinamensmuster::Teil::Name;
    m.trenner = QStringLiteral("-");
    m.leerzeichen = QString();
    m.datumsformat = Dateinamensmuster::Datumsformat::JJJJ_MM_TT;
    CHECK(m.dateiname(p) == QString::fromUtf8("2026-11-24-1234-JörgGroß.json"));

    // leere Bestandteile entfallen samt Trenner, verbotene Zeichen fallen weg
    Pruefling q;
    q.name = QStringLiteral("A/B:C");
    CHECK(m.dateiname(q) == QStringLiteral("ABC.json"));
    Pruefling leer;
    CHECK(m.dateiname(leer) == QStringLiteral("Pruefling.json"));

    // Speichern und Laden über QSettings (INI-Datei)
    QSettings ini(dir + QStringLiteral("/einst.ini"), QSettings::IniFormat);
    Einstellungen e;
    e.startRegelwerk = QStringLiteral("FIAE-2020");
    e.dateinamen = m;
    e.speichern(ini);
    ini.sync();
    QSettings ini2(dir + QStringLiteral("/einst.ini"), QSettings::IniFormat);
    const Einstellungen g = Einstellungen::laden(ini2);
    CHECK(g.startRegelwerk == QStringLiteral("FIAE-2020"));
    CHECK(g.dateinamen == m);
    CHECK(g.arbeitsordner.isEmpty() && g.ordnerMerken);

    e.arbeitsordner = QStringLiteral("/tmp/pruefungen");
    e.ordnerMerken = false;
    e.speichern(ini);
    ini.sync();
    QSettings ini3(dir + QStringLiteral("/einst.ini"), QSettings::IniFormat);
    const Einstellungen h = Einstellungen::laden(ini3);
    CHECK(h.arbeitsordner == QStringLiteral("/tmp/pruefungen") && !h.ordnerMerken);
    CHECK(h.ordner() == QStringLiteral("/tmp/pruefungen"));

    // alter Schlüssel „ordner“ wird als Arbeitsordner übernommen
    QSettings alt(dir + QStringLiteral("/alt.ini"), QSettings::IniFormat);
    alt.setValue(QStringLiteral("ordner"), QStringLiteral("/tmp/alt"));
    CHECK(Einstellungen::laden(alt).arbeitsordner == QStringLiteral("/tmp/alt"));

    // ohne gespeicherte Werte: Standard
    QSettings leerIni(dir + QStringLiteral("/leer.ini"), QSettings::IniFormat);
    const Einstellungen s = Einstellungen::laden(leerIni);
    CHECK(s.startRegelwerk.isEmpty());
    CHECK(s.dateinamen == Dateinamensmuster());
}

static void testWiederholung(const QString &dir)
{
    using namespace pihkx;
    // Fall wie in der Niederschrift (1. Wiederholung): T1, Projekt und WiSo übernommen, MEP in T23
    Pruefling p;
    p.name = QStringLiteral("Wiederholer");
    p.punkte = Eingabe{50, 73, 74, 39, 37, 60, Mep::Schrift2, 83};
    p.wiederholung = true;
    p.uebernommen[static_cast<int>(Bereich::Teil1)] = true;
    p.uebernommen[static_cast<int>(Bereich::Projekt)] = true;
    p.uebernommen[static_cast<int>(Bereich::Wiso)] = true;

    // Speichern und Laden
    const QString pfad = dir + QStringLiteral("/wiederholer.json");
    QString fehler;
    CHECK(p.speichern(pfad, QStringLiteral("x"), &fehler));
    Pruefling g;
    CHECK(Pruefling::laden(pfad, g, &fehler));
    CHECK(g.wiederholung);
    CHECK(g.istUebernommen(Bereich::Teil1));
    CHECK(g.istUebernommen(Bereich::Projekt));
    CHECK(!g.istUebernommen(Bereich::Schrift2));
    CHECK(g.istUebernommen(Bereich::Wiso));

    // ohne Wiederholung zählen die Haken nicht und werden nicht gespeichert
    Pruefling ohne = p;
    ohne.wiederholung = false;
    CHECK(!ohne.istUebernommen(Bereich::Teil1));
    CHECK(!ohne.toJson(QStringLiteral("x")).contains(QStringLiteral("wiederholung")));

    // unbekannter Bereich wird abgelehnt
    QJsonObject o = p.toJson(QStringLiteral("x"));
    QJsonObject w;
    w[QStringLiteral("uebernommen")] = QJsonArray{QStringLiteral("t99")};
    o[QStringLiteral("wiederholung")] = w;
    CHECK(!Pruefling::fromJson(o, g, &fehler));

    // Niederschrift: Projekt nicht rot (vorgedruckt), Summen rot (wegen MEP), B-Spalte mit X
    const QString n = ausgabeblattHtml(AusgabeblattArt::Niederschrift, p, QStringLiteral("x"));
    CHECK(!n.contains(QStringLiteral("class='r hand'>73<")));
    CHECK(n.contains(QStringLiteral("class='r hand'>5210<")));
    CHECK(n.count(QStringLiteral(">X<")) == 3);
    // ohne MEP und mit übernommenem Projekt druckt die IHK auch die Summen vor
    p.punkte.mep = Mep::Keine;
    const QString n2 = ausgabeblattHtml(AusgabeblattArt::Niederschrift, p, QStringLiteral("x"));
    CHECK(n2.contains(QStringLiteral(">5060<")));
    CHECK(!n2.contains(QStringLiteral("hand'>5060<")));
    CHECK(!n2.contains(QStringLiteral("&nbsp;5060&nbsp;")));
    // Übersicht nennt übernommene Bereiche
    const QString u = ausgabeblattHtml(AusgabeblattArt::Uebersicht, p, QStringLiteral("x"));
    CHECK(u.count(QStringLiteral("(übernommen)")) == 3);
}

static void testMepGeplant(const QString &dir)
{
    using namespace pihkx;
    Pruefling p;
    p.name = QStringLiteral("Geplant");
    p.punkte = Eingabe{50, 55, 55, 45, 40, 55, Mep::Schrift1, 0};
    p.mepOffen = true;
    // nicht eingerechnet: Ergebnis wie ohne MEP
    const Rechner r;
    CHECK(!r.bewerte(p.rechenEingabe()).mepAngewendet);
    CHECK_EQ(r.bewerte(p.rechenEingabe()).werte.schrift1, 45);

    const QJsonObject o = p.toJson(QStringLiteral("x"));
    CHECK(o.value(QStringLiteral("mep")).toObject().value(QStringLiteral("punkte")).isNull());
    const QString pfad = dir + QStringLiteral("/geplant.json");
    QString fehler;
    CHECK(p.speichern(pfad, QStringLiteral("x"), &fehler));
    Pruefling g;
    CHECK(Pruefling::laden(pfad, g, &fehler));
    CHECK(g.mepOffen);
    CHECK(g.punkte.mep == Mep::Schrift1);

    const QString u = ausgabeblattHtml(AusgabeblattArt::Uebersicht, g, QStringLiteral("x"));
    CHECK(u.contains(QStringLiteral("Ergänzungsprüfung geplant")));
    CHECK(u.contains(QStringLiteral("Nicht bestanden")));
    const QString n = ausgabeblattHtml(AusgabeblattArt::Niederschrift, g, QStringLiteral("x"));
    CHECK(n.contains(QStringLiteral("Ergänzungsprüfung geplant")));
    CHECK(!n.contains(QStringLiteral("nicht zulässig")));
}

static void testSitzung()
{
    using namespace pihkx;
    PrueferListe l;
    // Referenzen aus neuerPruefer werden beim nächsten Einfügen ungültig: IDs sofort merken
    const QString a = l.neuerPruefer(QStringLiteral("Anna")).id;
    const QString b = l.neuerPruefer(QStringLiteral("Bernd")).id;
    const QString c = l.neuerPruefer(QStringLiteral("Carla")).id;
    auto &x = l.neuerAusschuss(QStringLiteral("FISI 1"), QStringLiteral("FISI-2020"));
    x.mitglieder = {a, b};
    const QString x1 = x.id;
    auto &y = l.neuerAusschuss(QStringLiteral("FISI 2"), QStringLiteral("FISI-2020"));
    y.mitglieder = {b, c};
    const QString y1 = y.id;
    l.neuerAusschuss(QStringLiteral("FIAE 1"), QStringLiteral("FIAE-2020"));

    Sitzung s;
    int signale = 0;
    QObject::connect(&s, &Sitzung::geaendert, [&] { ++signale; });
    s.setzeListe(l);
    CHECK(s.ausschussId() == x1);   // erster Ausschuss der Fachrichtung
    CHECK_EQ(s.pruefer().size(), 2);
    s.setzeGeaendert(false);

    // MEP: ohne Punkte nicht zulässig (alles 0 → nicht zu retten)
    CHECK(!s.setzeMepBereich(Mep::Schrift1));
    const Eingabe e{50, 55, 55, 45, 40, 55, Mep::Keine, 0};
    s.setzePunkte(Sitzung::Feld::Teil1, e.teil1);
    s.setzePunkte(Sitzung::Feld::Doku, e.doku);
    s.setzePunkte(Sitzung::Feld::Praesentation, e.praesentation);
    s.setzePunkte(Sitzung::Feld::Schrift1, e.schrift1);
    s.setzePunkte(Sitzung::Feld::Schrift2, e.schrift2);
    s.setzePunkte(Sitzung::Feld::Wiso, e.wiso);
    CHECK(s.istGeaendert());
    CHECK(s.setzeMepBereich(Mep::Schrift1));
    CHECK(s.mepOffen());
    CHECK(!s.ergebnis().mepAngewendet);   // geplant, noch nicht eingerechnet
    s.setzeMepPunkte(59);
    CHECK(!s.mepOffen());
    CHECK(s.ergebnis().mepAngewendet);
    CHECK_EQ(s.ergebnis().teil2, 53);
    CHECK_EQ(s.ergebnis().gesamt, 52);
    CHECK(!s.setzeMepBereich(Mep::Wiso));   // WISO 55: nicht zulässig
    CHECK(s.mepBereich() == Mep::Schrift1);
    // T22 auf 50: MEP dort nicht mehr zulässig → verworfen
    s.setzePunkte(Sitzung::Feld::Schrift1, 50);
    CHECK(s.mepBereich() == Mep::Keine);
    s.setzePunkte(Sitzung::Feld::Schrift1, 45);

    // Rollen und Ausschusswechsel: gleiche Prüfer behalten ihre Rollen
    s.setzeRolle(0, Sitzung::Rolle::Erstkorrektur, true);    // Anna
    s.setzeRolle(1, Sitzung::Rolle::Zweitkorrektur, true);   // Bernd
    s.setzeRolle(1, Sitzung::Rolle::Anwesend, true);
    s.waehleAusschuss(y1);
    CHECK_EQ(s.pruefer().size(), 2);
    CHECK(s.pruefer()[0].id == b);
    CHECK(s.pruefer()[0].k2 && s.pruefer()[0].anwesend);
    CHECK(!s.pruefer()[1].k1);
    s.waehleAusschuss(QStringLiteral("gibt-es-nicht"));   // wird ignoriert
    CHECK(s.ausschussId() == y1);

    // Neu: Punkte weg, Korrektoren weg, Anwesenheit bleibt
    s.neu();
    CHECK(!s.istGeaendert());
    CHECK_EQ(s.punkte().schrift1, 0);
    CHECK(!s.pruefer()[0].k2);
    CHECK(s.pruefer()[0].anwesend);
    // Neu inklusive Anwesenheit
    s.neu(true);
    CHECK(!s.pruefer()[0].anwesend && !s.pruefer()[0].k1 && !s.pruefer()[0].k2);

    // Laden mit unbekanntem Ausschuss: Prüfer aus der Datei
    Pruefling p;
    p.ausschussName = QStringLiteral("Alter Ausschuss");
    p.pruefer = {{QStringLiteral("z"), QStringLiteral("Zora"), true, false, true}};
    p.punkte = e;
    p.punkte.mep = Mep::Schrift2;
    p.mepOffen = true;
    s.lade(p);
    CHECK(s.ausschussId() == QLatin1String(Sitzung::DateiAusschussId));
    CHECK(s.dateiAusschussName() == QStringLiteral("Alter Ausschuss"));
    CHECK_EQ(s.pruefer().size(), 1);
    CHECK(s.mepBereich() == Mep::Schrift2 && s.mepOffen());
    CHECK(!s.istGeaendert());
    const Pruefling zurueck = s.alsPruefling();
    CHECK(zurueck.ausschussName == QStringLiteral("Alter Ausschuss"));
    CHECK(zurueck.mepOffen);
    // Fachrichtungswechsel: Ausschuss der neuen Fachrichtung
    s.setzeRegelwerk(QStringLiteral("FIAE-2020"));
    CHECK(s.alsPruefling().ausschussName == QStringLiteral("Alter Ausschuss")
          || s.alsPruefling().ausschussName == QStringLiteral("FIAE 1"));
    CHECK(signale > 0);

    // Laden einer Datei ohne Ausschuss und ohne Prüfer: Ausschuss aus der Prüferliste
    {
        Pruefling leer;
        leer.regelwerk = QStringLiteral("FISI-2020");
        leer.punkte = e;
        s.lade(leer);   // vorher Datei-Ausschuss bzw. FIAE → erster FISI-Ausschuss
        CHECK(s.dateiAusschussName().isEmpty());
        CHECK(s.ausschussId() == x1);
        CHECK_EQ(s.pruefer().size(), 2);
        CHECK(!s.pruefer()[0].k1 && !s.pruefer()[0].anwesend);
        CHECK(!s.istGeaendert());
        s.waehleAusschuss(y1);
        s.setzeGeaendert(false);
        s.lade(leer);   // bisheriger Ausschuss passt zur Fachrichtung → bleibt
        CHECK(s.ausschussId() == y1);
        CHECK(s.dateiAusschussName().isEmpty());
    }

    // Uhr: Start/Stopp markiert geändert, Laden nicht
    s.setzeGeaendert(false);
    s.uhr()->setzeSekunden(30);
    CHECK(!s.istGeaendert());
    s.uhr()->zuruecksetzen();
    CHECK(s.istGeaendert());
}

// Austausch von Prüflingsdateien zwischen Prüfern mit eigenen Prüferlisten
static void testAustausch()
{
    // Frank: eigener Ausschuss mit eigenen IDs
    PrueferListe frank;
    const QString fa = frank.neuerPruefer(QStringLiteral("Hans Müller")).id;
    const QString fb = frank.neuerPruefer(QStringLiteral("Eva Schmidt")).id;
    auto &fx = frank.neuerAusschuss(QStringLiteral("FISI Frank"), QStringLiteral("FISI-2020"));
    fx.mitglieder = {fa, fb};
    Sitzung sf;
    sf.setzeListe(frank);
    sf.setzeName(QStringLiteral("Prüfling"));
    sf.setzeRolle(0, Sitzung::Rolle::Erstkorrektur, true);
    sf.setzeRolle(0, Sitzung::Rolle::Anwesend, true);
    sf.setzeRolle(1, Sitzung::Rolle::Zweitkorrektur, true);
    const Pruefling datei = sf.alsPruefling();

    // Kollege: anderer Ausschuss, andere Schreibweise, andere IDs
    PrueferListe kollege;
    const QString ka = kollege.neuerPruefer(QStringLiteral("Müller, Hans")).id;
    const QString kb = kollege.neuerPruefer(QStringLiteral("Schmidt, Eva")).id;
    auto &kx = kollege.neuerAusschuss(QStringLiteral("FISI Kollege"), QStringLiteral("FISI-2020"));
    kx.mitglieder = {ka, kb};
    const QString kid = kx.id;
    Sitzung sk;
    sk.setzeListe(kollege);
    sk.lade(datei);
    CHECK(sk.ausschussId() == QLatin1String(Sitzung::DateiAusschussId));
    CHECK(sk.dateiAusschussName() == QStringLiteral("FISI Frank"));
    CHECK_EQ(sk.pruefer().size(), 2);
    CHECK(sk.pruefer()[0].k1 && sk.pruefer()[0].anwesend && sk.pruefer()[1].k2);
    CHECK(!sk.istGeaendert());
    // unverändert speichern: Besetzung bleibt
    CHECK_EQ(sk.alsPruefling().pruefer.size(), 2);
    CHECK(sk.alsPruefling().ausschussName == QStringLiteral("FISI Frank"));

    // Wechsel auf eigenen Ausschuss verwirft Rollen → wird gemeldet
    CHECK(sk.verwirftDateiRollen(kid));
    CHECK(!sk.verwirftDateiRollen(QLatin1String(Sitzung::DateiAusschussId)));
    sk.waehleAusschuss(kid);
    CHECK(sk.ausschussId() == kid);
    CHECK(!sk.pruefer()[0].k1 && !sk.pruefer()[1].k2);
    CHECK(!sk.verwirftDateiRollen(QLatin1String(Sitzung::DateiAusschussId)));
    // zurück: Prüfer und Rollen aus der Datei sind wieder da
    sk.waehleAusschuss(QLatin1String(Sitzung::DateiAusschussId));
    CHECK_EQ(sk.pruefer().size(), 2);
    CHECK(sk.pruefer()[0].name == QStringLiteral("Hans Müller"));
    CHECK(sk.pruefer()[0].k1 && sk.pruefer()[0].anwesend && sk.pruefer()[1].k2);
    CHECK_EQ(sk.alsPruefling().pruefer.size(), 2);
    // Rollen im Datei-Ausschuss ändern, hin und zurück: Änderung bleibt
    sk.setzeRolle(1, Sitzung::Rolle::Anwesend, true);
    sk.waehleAusschuss(kid);
    sk.waehleAusschuss(QLatin1String(Sitzung::DateiAusschussId));
    CHECK(sk.pruefer()[1].anwesend);
    // Fachrichtungswechsel und zurück: ebenfalls wiederherstellbar
    sk.setzeRegelwerk(QStringLiteral("FIAE-2020"));
    sk.setzeRegelwerk(QStringLiteral("FISI-2020"));
    sk.waehleAusschuss(QLatin1String(Sitzung::DateiAusschussId));
    CHECK(sk.pruefer()[0].k1 && sk.pruefer()[1].k2);

    // Datei des Kollegen ohne Rollen: kein Verlust, keine Rückfrage nötig
    Pruefling ohneRollen = datei;
    for (PrueferEintrag &e : ohneRollen.pruefer)
        e.k1 = e.k2 = e.anwesend = false;
    sk.lade(ohneRollen);
    CHECK(!sk.verwirftDateiRollen(kid));

    // Eigene Datei, deren Prüfer im Zielausschuss stehen: keine Rückfrage
    sf.lade(datei);
    CHECK(sf.ausschussId() == fx.id);
    CHECK(!sf.verwirftDateiRollen(fx.id));

    // Nach einer fremden Datei eine eigene öffnen: kein Rest des Datei-Ausschusses
    sk.lade(datei);
    Pruefling eigene = sk.alsPruefling();
    eigene.ausschussId = kid;
    eigene.ausschussName = QStringLiteral("FISI Kollege");
    eigene.pruefer = {{ka, QStringLiteral("Müller, Hans"), false, true, true}};
    sk.lade(eigene);
    CHECK(sk.ausschussId() == kid);
    CHECK(sk.dateiAusschussName().isEmpty());
    CHECK(sk.pruefer()[0].k2);
    for (const auto &a : sk.ausschussAuswahl())
        CHECK(a.first != QLatin1String(Sitzung::DateiAusschussId));
}

// Prüflingsdatei mit doppelten/leeren Prüfereinträgen, Prüferliste mit doppelter Ausschuss-ID
static void testRobustesLaden()
{
    QJsonObject root = Pruefling().toJson(QStringLiteral("test"));
    root["regelwerk"] = QStringLiteral("FISI-2020");
    QJsonArray pa;
    auto eintrag = [](const QString &id, const QString &name, bool k1, bool k2, bool an) {
        QJsonObject o;
        o["id"] = id;
        o["name"] = name;
        o["erstkorrektur"] = k1;
        o["zweitkorrektur"] = k2;
        o["anwesend"] = an;
        return o;
    };
    pa.append(eintrag(QStringLiteral("x"), QStringLiteral("Anna"), true, false, false));
    pa.append(eintrag(QStringLiteral("x"), QStringLiteral("Anna"), false, false, true));
    pa.append(eintrag(QString(), QString(), true, false, false));
    pa.append(QJsonValue(42));
    pa.append(eintrag(QString(), QStringLiteral("Ohne ID"), false, true, false));
    root["pruefer"] = pa;
    Pruefling p;
    QString fehler;
    CHECK(Pruefling::fromJson(root, p, &fehler));
    CHECK_EQ(p.pruefer.size(), 2);
    CHECK(p.pruefer[0].k1 && p.pruefer[0].anwesend);
    CHECK(p.pruefer[1].name == QStringLiteral("Ohne ID") && p.pruefer[1].k2);

    PrueferListe l;
    l.neuerAusschuss(QStringLiteral("A"), QStringLiteral("FISI-2020"));
    QJsonObject lj = l.toJson();
    QJsonArray aa = lj.value("ausschuesse").toArray();
    aa.append(aa.first());
    lj["ausschuesse"] = aa;
    PrueferListe ziel;
    CHECK(!PrueferListe::fromJson(lj, ziel, &fehler));
    CHECK(fehler.contains(QStringLiteral("doppelt")));
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    testPrueferListe(tmp.path());
    testPruefling(tmp.path());
    testBesetzung();
    testAusgabeblatt();
    testBericht(tmp.path());
    testEinstellungen(tmp.path());
    testWiederholung(tmp.path());
    testMepGeplant(tmp.path());
    testSitzung();
    testAustausch();
    testRobustesLaden();
    TEST_ENDE();
}

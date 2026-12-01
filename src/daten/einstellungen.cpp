#include "einstellungen.h"

#include "pruefling.h"

#include <QRegularExpression>
#include <QSettings>
#include <QStringList>

namespace pihkx {

namespace {

// Zeichen entfernen, die in Dateinamen unter Windows/macOS Probleme machen
QString ohneVerboteneZeichen(QString s)
{
    s.replace(QRegularExpression(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1F]")), QString());
    return s.trimmed();
}

const char *teilName(Dateinamensmuster::Teil t)
{
    switch (t) {
    case Dateinamensmuster::Teil::Name: return "name";
    case Dateinamensmuster::Teil::Datum: return "datum";
    case Dateinamensmuster::Teil::Nummer: return "nummer";
    case Dateinamensmuster::Teil::Leer: break;
    }
    return "leer";
}

Dateinamensmuster::Teil teilAus(const QString &s, Dateinamensmuster::Teil standard)
{
    if (s == QLatin1String("name")) return Dateinamensmuster::Teil::Name;
    if (s == QLatin1String("datum")) return Dateinamensmuster::Teil::Datum;
    if (s == QLatin1String("nummer")) return Dateinamensmuster::Teil::Nummer;
    if (s == QLatin1String("leer")) return Dateinamensmuster::Teil::Leer;
    return standard;
}

const char *formatName(Dateinamensmuster::Datumsformat f)
{
    switch (f) {
    case Dateinamensmuster::Datumsformat::JJJJ_MM_TT: return "JJJJ-MM-TT";
    case Dateinamensmuster::Datumsformat::TTMMJJJJ: return "TTMMJJJJ";
    case Dateinamensmuster::Datumsformat::JJJJMMTT: break;
    }
    return "JJJJMMTT";
}

} // namespace

QString Dateinamensmuster::dateiname(const Pruefling &p) const
{
    QStringList stuecke;
    for (Teil t : teile) {
        QString s;
        switch (t) {
        case Teil::Name:
            s = ohneVerboteneZeichen(p.name);
            s.replace(QRegularExpression(QStringLiteral("\\s+")), ohneVerboteneZeichen(leerzeichen));
            break;
        case Teil::Datum:
            if (p.datum.isValid()) {
                const char *f = datumsformat == Datumsformat::JJJJ_MM_TT ? "yyyy-MM-dd"
                                : datumsformat == Datumsformat::TTMMJJJJ  ? "ddMMyyyy"
                                                                          : "yyyyMMdd";
                s = p.datum.toString(QString::fromLatin1(f));
            }
            break;
        case Teil::Nummer:
            s = ohneVerboteneZeichen(p.nummer);
            s.replace(QRegularExpression(QStringLiteral("\\s+")), QString());
            break;
        case Teil::Leer:
            break;
        }
        if (!s.isEmpty())
            stuecke << s;
    }
    QString name = stuecke.join(ohneVerboteneZeichen(trenner));
    if (name.isEmpty())
        name = QStringLiteral("Pruefling");
    return name + QStringLiteral(".json");
}

bool Dateinamensmuster::operator==(const Dateinamensmuster &o) const
{
    return teile[0] == o.teile[0] && teile[1] == o.teile[1] && teile[2] == o.teile[2] && trenner == o.trenner
           && leerzeichen == o.leerzeichen && datumsformat == o.datumsformat;
}

QString Einstellungen::ordner() const
{
    return arbeitsordner.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) : arbeitsordner;
}

Einstellungen Einstellungen::laden(QSettings &s)
{
    Einstellungen e;
    e.startRegelwerk = s.value(QStringLiteral("einstellungen/startRegelwerk")).toString();
    e.ansicht = s.value(QStringLiteral("einstellungen/ansicht"), e.ansicht).toString();
    // früher ohne Einstellung unter „ordner“ (zuletzt benutzter Ordner) gemerkt
    e.arbeitsordner = s.value(QStringLiteral("einstellungen/arbeitsordner"), s.value(QStringLiteral("ordner"))).toString();
    e.ordnerMerken = s.value(QStringLiteral("einstellungen/ordnerMerken"), true).toBool();
    e.sollzeitMinuten = qBound(1, s.value(QStringLiteral("einstellungen/sollzeitMinuten"), 15).toInt(), 180);
    s.beginGroup(QStringLiteral("dateinamen"));
    const Dateinamensmuster std;
    for (int i = 0; i < 3; ++i)
        e.dateinamen.teile[i] = teilAus(s.value(QStringLiteral("teil%1").arg(i + 1)).toString(), std.teile[i]);
    e.dateinamen.trenner = s.value(QStringLiteral("trenner"), std.trenner).toString();
    e.dateinamen.leerzeichen = s.value(QStringLiteral("leerzeichen"), std.leerzeichen).toString();
    const QString f = s.value(QStringLiteral("datumsformat")).toString();
    e.dateinamen.datumsformat = f == QLatin1String("JJJJ-MM-TT") ? Dateinamensmuster::Datumsformat::JJJJ_MM_TT
                                : f == QLatin1String("TTMMJJJJ") ? Dateinamensmuster::Datumsformat::TTMMJJJJ
                                                                 : Dateinamensmuster::Datumsformat::JJJJMMTT;
    s.endGroup();
    return e;
}

void Einstellungen::speichern(QSettings &s) const
{
    s.setValue(QStringLiteral("einstellungen/startRegelwerk"), startRegelwerk);
    s.setValue(QStringLiteral("einstellungen/sollzeitMinuten"), sollzeitMinuten);
    s.setValue(QStringLiteral("einstellungen/ansicht"), ansicht);
    s.setValue(QStringLiteral("einstellungen/arbeitsordner"), arbeitsordner);
    s.setValue(QStringLiteral("einstellungen/ordnerMerken"), ordnerMerken);
    s.beginGroup(QStringLiteral("dateinamen"));
    for (int i = 0; i < 3; ++i)
        s.setValue(QStringLiteral("teil%1").arg(i + 1), QString::fromLatin1(teilName(dateinamen.teile[i])));
    s.setValue(QStringLiteral("trenner"), dateinamen.trenner);
    s.setValue(QStringLiteral("leerzeichen"), dateinamen.leerzeichen);
    s.setValue(QStringLiteral("datumsformat"), QString::fromLatin1(formatName(dateinamen.datumsformat)));
    s.endGroup();
}

} // namespace pihkx

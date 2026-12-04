#include "pruefling.h"
#include "einstellungen.h"
#include "jsondatei.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QRegularExpression>

namespace pihkx {

namespace {

QString tr(const char *s) { return QCoreApplication::translate("pihkx", s); }

void setze(QString *fehler, const QString &text)
{
    if (fehler)
        *fehler = text;
}

const char *const kBereichSchluessel[AnzahlBereiche] = {"teil1", "projekt", "schrift1", "schrift2", "wiso"};
const char *kMepSchluessel[] = {"", "schrift1", "schrift2", "wiso"};

bool lesePunkte(const QJsonObject &o, const char *feld, int &ziel, QString *fehler)
{
    const QJsonValue v = o.value(QLatin1String(feld));
    if (v.isUndefined() || v.isNull()) {
        ziel = 0;
        return true;
    }
    const double d = v.toDouble(-1);
    if (!v.isDouble() || d != static_cast<int>(d) || d < 0 || d > 100) {
        setze(fehler, tr("Ungültiger Punktwert für „%1“ (erlaubt: ganze Zahl 0–100).").arg(QLatin1String(feld)));
        return false;
    }
    ziel = static_cast<int>(d);
    return true;
}

} // namespace

QJsonObject Pruefling::toJson(const QString &programmVersion) const
{
    QJsonObject root;
    root["format"] = QStringLiteral("pihkx-pruefling");
    root["version"] = FormatVersion;
    root["programm"] = QStringLiteral("PIHKX ") + programmVersion;
    root["regelwerk"] = regelwerk;

    QJsonObject p;
    p["name"] = name;
    p["nummer"] = nummer;
    root["pruefling"] = p;
    root["datum"] = datum.isValid() ? datum.toString(Qt::ISODate) : QString();

    QJsonObject pk;
    pk["teil1"] = punkte.teil1;
    pk["doku"] = punkte.doku;
    pk["praesentation"] = punkte.praesentation;
    pk["schrift1"] = punkte.schrift1;
    pk["schrift2"] = punkte.schrift2;
    pk["wiso"] = punkte.wiso;
    root["punkte"] = pk;

    if (punkte.mep != Mep::Keine) {
        QJsonObject mep;
        mep["bereich"] = QLatin1String(kMepSchluessel[static_cast<int>(punkte.mep)]);
        mep["punkte"] = mepOffen ? QJsonValue(QJsonValue::Null) : QJsonValue(punkte.mepPunkte);
        root["mep"] = mep;
    } else {
        root["mep"] = QJsonValue::Null;
    }

    QJsonObject a;
    a["id"] = ausschussId;
    a["name"] = ausschussName;
    root["ausschuss"] = a;

    QJsonArray pa;
    for (const PrueferEintrag &e : pruefer) {
        if (!e.k1 && !e.k2 && !e.anwesend)
            continue;   // nur beteiligte Prüfer speichern
        QJsonObject o;
        o["id"] = e.id;
        o["name"] = e.name;
        o["erstkorrektur"] = e.k1;
        o["zweitkorrektur"] = e.k2;
        o["anwesend"] = e.anwesend;
        pa.append(o);
    }
    root["pruefer"] = pa;
    root["pruefungszeitSekunden"] = pruefungszeitSekunden;
    if (wiederholung) {
        QJsonArray ue;
        for (int i = 0; i < AnzahlBereiche; ++i)
            if (uebernommen[i])
                ue.append(QLatin1String(kBereichSchluessel[i]));
        QJsonObject w;
        w["uebernommen"] = ue;
        root["wiederholung"] = w;
    }
    return root;
}

bool Pruefling::fromJson(const QJsonObject &root, Pruefling &ziel, QString *fehler)
{
    if (root.value("format").toString() != QLatin1String("pihkx-pruefling")) {
        setze(fehler, tr("Das ist keine Prüflingsdatei von PIHKX."));
        return false;
    }
    if (root.value("version").toInt() > FormatVersion) {
        setze(fehler, tr("Die Datei stammt aus einer neueren PIHKX-Version (Format %1).")
                          .arg(root.value("version").toInt()));
        return false;
    }
    Pruefling neu;
    neu.regelwerk = root.value("regelwerk").toString();
    if (!Regelwerk::finde(neu.regelwerk.toStdString())) {
        setze(fehler, tr("Unbekannte Fachrichtung/Regelwerk „%1“.").arg(neu.regelwerk));
        return false;
    }
    const QJsonObject p = root.value("pruefling").toObject();
    neu.name = p.value("name").toString();
    neu.nummer = p.value("nummer").toString();

    const QString datum = root.value("datum").toString();
    if (!datum.isEmpty()) {
        neu.datum = QDate::fromString(datum, Qt::ISODate);
        if (!neu.datum.isValid()) {
            setze(fehler, tr("Ungültiges Datum „%1“ (erwartet JJJJ-MM-TT).").arg(datum));
            return false;
        }
    }

    const QJsonObject pk = root.value("punkte").toObject();
    if (!lesePunkte(pk, "teil1", neu.punkte.teil1, fehler) || !lesePunkte(pk, "doku", neu.punkte.doku, fehler)
        || !lesePunkte(pk, "praesentation", neu.punkte.praesentation, fehler)
        || !lesePunkte(pk, "schrift1", neu.punkte.schrift1, fehler)
        || !lesePunkte(pk, "schrift2", neu.punkte.schrift2, fehler)
        || !lesePunkte(pk, "wiso", neu.punkte.wiso, fehler))
        return false;

    const QJsonValue mepV = root.value("mep");
    if (mepV.isObject()) {
        const QJsonObject mep = mepV.toObject();
        const QString b = mep.value("bereich").toString();
        neu.punkte.mep = Mep::Keine;
        for (int i = 1; i <= 3; ++i)
            if (b == QLatin1String(kMepSchluessel[i]))
                neu.punkte.mep = static_cast<Mep>(i);
        if (neu.punkte.mep == Mep::Keine) {
            setze(fehler, tr("Unbekannter Bereich der mündlichen Ergänzungsprüfung „%1“.").arg(b));
            return false;
        }
        if (mep.value("punkte").isNull()) {
            neu.mepOffen = true;   // geplant, Punkte noch offen
            neu.punkte.mepPunkte = 0;
        } else if (!lesePunkte(mep, "punkte", neu.punkte.mepPunkte, fehler)) {
            return false;
        }
    }

    const QJsonObject a = root.value("ausschuss").toObject();
    neu.ausschussId = a.value("id").toString();
    neu.ausschussName = a.value("name").toString();

    for (const QJsonValue &v : root.value("pruefer").toArray()) {
        if (!v.isObject())
            continue;
        const QJsonObject o = v.toObject();
        PrueferEintrag e;
        e.id = o.value("id").toString();
        e.name = o.value("name").toString();
        e.k1 = o.value("erstkorrektur").toBool();
        e.k2 = o.value("zweitkorrektur").toBool();
        e.anwesend = o.value("anwesend").toBool();
        if (e.id.isEmpty() && e.name.trimmed().isEmpty())
            continue;   // leerer Eintrag
        // gleiche ID mehrfach (z. B. von Hand bearbeitet): eine Zeile, Rollen vereinigen
        bool doppelt = false;
        for (PrueferEintrag &x : neu.pruefer)
            if (!e.id.isEmpty() && x.id == e.id) {
                x.k1 = x.k1 || e.k1;
                x.k2 = x.k2 || e.k2;
                x.anwesend = x.anwesend || e.anwesend;
                doppelt = true;
            }
        if (!doppelt)
            neu.pruefer.append(e);
    }
    neu.pruefungszeitSekunden = root.value("pruefungszeitSekunden").toInt();
    const QJsonValue wv = root.value("wiederholung");
    if (wv.isObject()) {
        neu.wiederholung = true;
        for (const QJsonValue &v : wv.toObject().value("uebernommen").toArray()) {
            bool bekannt = false;
            for (int i = 0; i < AnzahlBereiche; ++i)
                if (v.toString() == QLatin1String(kBereichSchluessel[i])) {
                    neu.uebernommen[i] = true;
                    bekannt = true;
                }
            if (!bekannt) {
                setze(fehler, tr("Unbekannter übernommener Bereich „%1“.").arg(v.toString()));
                return false;
            }
        }
    }
    ziel = neu;
    return true;
}

bool Pruefling::speichern(const QString &pfad, const QString &programmVersion, QString *fehler) const
{
    return schreibeJsonDatei(pfad, toJson(programmVersion), fehler);
}

bool Pruefling::laden(const QString &pfad, Pruefling &ziel, QString *fehler)
{
    QJsonObject root;
    if (!leseJsonDatei(pfad, root, fehler))
        return false;
    return fromJson(root, ziel, fehler);
}

QString Pruefling::dateinamenVorschlag() const
{
    return Dateinamensmuster().dateiname(*this);
}

BesetzungsBefund pruefeBesetzung(const QList<PrueferEintrag> &pruefer)
{
    BesetzungsBefund b;
    int k1 = 0, k2 = 0, anwesend = 0;
    for (const PrueferEintrag &e : pruefer) {
        k1 += e.k1;
        k2 += e.k2;
        anwesend += e.anwesend;
        if (e.k1 && e.k2)
            b.fehler << tr("%1 ist als Erst- und als Zweitkorrektor markiert.").arg(e.name);
        if ((e.k1 || e.k2) && !e.anwesend)
            b.hinweise << tr("%1 korrigiert, ist aber nicht als anwesend markiert.").arg(e.name);
    }
    if (k1 == 0) b.fehler << tr("Kein Erstkorrektor markiert.");
    if (k1 > 1) b.fehler << tr("Mehrere Erstkorrektoren markiert.");
    if (k2 == 0) b.fehler << tr("Kein Zweitkorrektor markiert.");
    if (k2 > 1) b.fehler << tr("Mehrere Zweitkorrektoren markiert.");
    if (anwesend < 3) b.fehler << tr("Weniger als drei anwesende Prüfer.");
    return b;
}

} // namespace pihkx

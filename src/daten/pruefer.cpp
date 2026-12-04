#include "pruefer.h"
#include "jsondatei.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QStandardPaths>
#include <QUuid>

namespace pihkx {

namespace {

QString tr(const char *s) { return QCoreApplication::translate("pihkx", s); }

void setze(QString *fehler, const QString &text)
{
    if (fehler)
        *fehler = text;
}

} // namespace

QString gruppeText(Gruppe g)
{
    switch (g) {
    case Gruppe::Arbeitgeber:  return tr("Arbeitgeber");
    case Gruppe::Arbeitnehmer: return tr("Arbeitnehmer");
    case Gruppe::Lehrkraft:    return tr("Lehrkraft");
    case Gruppe::Keine:        break;
    }
    return QString();
}

QString gruppeSchluessel(Gruppe g)
{
    switch (g) {
    case Gruppe::Arbeitgeber:  return QStringLiteral("arbeitgeber");
    case Gruppe::Arbeitnehmer: return QStringLiteral("arbeitnehmer");
    case Gruppe::Lehrkraft:    return QStringLiteral("lehrkraft");
    case Gruppe::Keine:        break;
    }
    return QString();
}

Gruppe gruppeAusSchluessel(const QString &s)
{
    if (s == QLatin1String("arbeitgeber")) return Gruppe::Arbeitgeber;
    if (s == QLatin1String("arbeitnehmer")) return Gruppe::Arbeitnehmer;
    if (s == QLatin1String("lehrkraft")) return Gruppe::Lehrkraft;
    return Gruppe::Keine;
}

QString PrueferListe::standardPfad()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/pruefer.json");
}

QString PrueferListe::neueId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QJsonObject PrueferListe::toJson() const
{
    QJsonArray pa;
    for (const Pruefer &p : pruefer) {
        QJsonObject o;
        o["id"] = p.id;
        o["name"] = p.name;
        if (p.gruppe != Gruppe::Keine) o["gruppe"] = gruppeSchluessel(p.gruppe);
        if (!p.telefonFirma.isEmpty()) o["telefonFirma"] = p.telefonFirma;
        if (!p.telefonPrivat.isEmpty()) o["telefonPrivat"] = p.telefonPrivat;
        if (!p.email.isEmpty()) o["email"] = p.email;
        if (!p.bemerkung.isEmpty()) o["bemerkung"] = p.bemerkung;
        pa.append(o);
    }
    QJsonArray aa;
    for (const Ausschuss &a : ausschuesse) {
        QJsonObject o;
        o["id"] = a.id;
        o["name"] = a.name;
        o["regelwerk"] = a.regelwerk;
        o["mitglieder"] = QJsonArray::fromStringList(a.mitglieder);
        aa.append(o);
    }
    QJsonObject root;
    root["format"] = QStringLiteral("pihkx-prueferliste");
    root["version"] = FormatVersion;
    root["pruefer"] = pa;
    root["ausschuesse"] = aa;
    return root;
}

bool PrueferListe::fromJson(const QJsonObject &root, PrueferListe &ziel, QString *fehler)
{
    if (root.value("format").toString() != QLatin1String("pihkx-prueferliste")) {
        setze(fehler, tr("Das ist keine Prüferliste von PIHKX."));
        return false;
    }
    if (root.value("version").toInt() > FormatVersion) {
        setze(fehler, tr("Die Prüferliste stammt aus einer neueren PIHKX-Version (Format %1).")
                          .arg(root.value("version").toInt()));
        return false;
    }
    PrueferListe neu;
    for (const QJsonValue &v : root.value("pruefer").toArray()) {
        const QJsonObject o = v.toObject();
        Pruefer p;
        p.id = o.value("id").toString();
        p.name = o.value("name").toString();
        if (p.id.isEmpty()) {
            setze(fehler, tr("Prüfer ohne ID in der Prüferliste (%1).").arg(p.name));
            return false;
        }
        if (neu.findePruefer(p.id)) {
            setze(fehler, tr("Prüfer-ID doppelt in der Prüferliste (%1).").arg(p.name));
            return false;
        }
        p.gruppe = gruppeAusSchluessel(o.value("gruppe").toString());
        p.telefonFirma = o.value("telefonFirma").toString();
        p.telefonPrivat = o.value("telefonPrivat").toString();
        p.email = o.value("email").toString();
        p.bemerkung = o.value("bemerkung").toString();
        neu.pruefer.append(p);
    }
    for (const QJsonValue &v : root.value("ausschuesse").toArray()) {
        const QJsonObject o = v.toObject();
        Ausschuss a;
        a.id = o.value("id").toString();
        a.name = o.value("name").toString();
        a.regelwerk = o.value("regelwerk").toString();
        if (a.id.isEmpty()) {
            setze(fehler, tr("Ausschuss ohne ID in der Prüferliste (%1).").arg(a.name));
            return false;
        }
        if (neu.findeAusschuss(a.id)) {
            setze(fehler, tr("Ausschuss-ID doppelt in der Prüferliste (%1).").arg(a.name));
            return false;
        }
        for (const QJsonValue &m : o.value("mitglieder").toArray()) {
            const QString id = m.toString();
            // unbekannte oder doppelte Verweise still überspringen
            if (neu.findePruefer(id) && !a.mitglieder.contains(id))
                a.mitglieder.append(id);
        }
        neu.ausschuesse.append(a);
    }
    ziel = neu;
    return true;
}

bool PrueferListe::laden(const QString &pfad, QString *fehler)
{
    if (!QFile::exists(pfad)) {
        pruefer.clear();
        ausschuesse.clear();
        return true;
    }
    QJsonObject root;
    if (!leseJsonDatei(pfad, root, fehler))
        return false;
    return fromJson(root, *this, fehler);
}

bool PrueferListe::speichern(const QString &pfad, QString *fehler) const
{
    return schreibeJsonDatei(pfad, toJson(), fehler);
}

const Pruefer *PrueferListe::findePruefer(const QString &id) const
{
    for (const Pruefer &p : pruefer)
        if (p.id == id)
            return &p;
    return nullptr;
}

Pruefer *PrueferListe::findePruefer(const QString &id)
{
    for (Pruefer &p : pruefer)
        if (p.id == id)
            return &p;
    return nullptr;
}

const Ausschuss *PrueferListe::findeAusschuss(const QString &id) const
{
    for (const Ausschuss &a : ausschuesse)
        if (a.id == id)
            return &a;
    return nullptr;
}

Ausschuss *PrueferListe::findeAusschuss(const QString &id)
{
    for (Ausschuss &a : ausschuesse)
        if (a.id == id)
            return &a;
    return nullptr;
}

QList<const Ausschuss *> PrueferListe::ausschuesseFuer(const QString &regelwerk) const
{
    QList<const Ausschuss *> r;
    for (const Ausschuss &a : ausschuesse)
        if (a.regelwerk == regelwerk)
            r.append(&a);
    return r;
}

QStringList PrueferListe::ausschuesseMitPruefer(const QString &prueferId) const
{
    QStringList r;
    for (const Ausschuss &a : ausschuesse)
        if (a.mitglieder.contains(prueferId))
            r.append(a.name);
    return r;
}

Pruefer &PrueferListe::neuerPruefer(const QString &name)
{
    Pruefer p;
    p.id = neueId();
    p.name = name;
    pruefer.append(p);
    return pruefer.last();
}

Ausschuss &PrueferListe::neuerAusschuss(const QString &name, const QString &regelwerk)
{
    Ausschuss a;
    a.id = neueId();
    a.name = name;
    a.regelwerk = regelwerk;
    ausschuesse.append(a);
    return ausschuesse.last();
}

void PrueferListe::entfernePruefer(const QString &id)
{
    for (Ausschuss &a : ausschuesse)
        a.mitglieder.removeAll(id);
    for (int i = 0; i < pruefer.size(); ++i)
        if (pruefer[i].id == id) {
            pruefer.removeAt(i);
            break;
        }
}

void PrueferListe::entferneAusschuss(const QString &id)
{
    for (int i = 0; i < ausschuesse.size(); ++i)
        if (ausschuesse[i].id == id) {
            ausschuesse.removeAt(i);
            break;
        }
}

} // namespace pihkx

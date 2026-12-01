#include "jsondatei.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>

namespace pihkx {

namespace {
void setze(QString *fehler, const QString &text)
{
    if (fehler)
        *fehler = text;
}
} // namespace

bool leseJsonDatei(const QString &pfad, QJsonObject &ziel, QString *fehler)
{
    QFile f(pfad);
    if (!f.exists()) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 gibt es nicht.").arg(pfad));
        return false;
    }
    if (!f.open(QIODevice::ReadOnly)) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 kann nicht gelesen werden: %2")
                          .arg(pfad, f.errorString()));
        return false;
    }
    QJsonParseError pe;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &pe);
    if (pe.error != QJsonParseError::NoError) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 ist kein gültiges JSON (Position %2: %3).")
                          .arg(pfad)
                          .arg(pe.offset)
                          .arg(pe.errorString()));
        return false;
    }
    if (!doc.isObject()) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 enthält kein JSON-Objekt.").arg(pfad));
        return false;
    }
    ziel = doc.object();
    return true;
}

bool schreibeJsonDatei(const QString &pfad, const QJsonObject &o, QString *fehler)
{
    const QFileInfo info(pfad);
    if (!QDir().mkpath(info.absolutePath())) {
        setze(fehler, QCoreApplication::translate("pihkx", "Der Ordner %1 kann nicht angelegt werden.")
                          .arg(info.absolutePath()));
        return false;
    }
    QSaveFile f(pfad);
    if (!f.open(QIODevice::WriteOnly)) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 kann nicht geschrieben werden: %2")
                          .arg(pfad, f.errorString()));
        return false;
    }
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        setze(fehler, QCoreApplication::translate("pihkx", "Die Datei %1 kann nicht gespeichert werden: %2")
                          .arg(pfad, f.errorString()));
        return false;
    }
    return true;
}

} // namespace pihkx

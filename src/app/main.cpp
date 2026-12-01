#include "hauptfenster.h"
#include "version.h"

#include <QApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // eigener Name/Organisation: Einstellungen getrennt vom alten PIHK
    QCoreApplication::setOrganizationName(PIHKX_ORGANIZATION);
    QCoreApplication::setOrganizationDomain(PIHKX_DOMAIN);
    QCoreApplication::setApplicationName(PIHKX_APP_NAME);
    QCoreApplication::setApplicationVersion(PIHKX_APP_VERSION_ANZEIGE);
#ifndef Q_OS_MACOS
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/symbole/pihkx-256.png")));
#endif

    // deutsche Texte für Qt-Standarddialoge und -knöpfe
    QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
    QTranslator qtDe;
    if (qtDe.load(QStringLiteral(":/i18n/qtbase_de.qm"))
        || qtDe.load(QStringLiteral("qtbase_de"), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtDe);

    Hauptfenster w;
    w.show();
    return app.exec();
}

#include "hauptfenster.h"
#include "version.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // eigener Name/Organisation: Einstellungen getrennt vom alten PIHK
    QCoreApplication::setOrganizationName(PIHKX_ORGANIZATION);
    QCoreApplication::setOrganizationDomain(PIHKX_DOMAIN);
    QCoreApplication::setApplicationName(PIHKX_APP_NAME);
    QCoreApplication::setApplicationVersion(PIHKX_APP_VERSION);

    Hauptfenster w;
    w.show();
    return app.exec();
}

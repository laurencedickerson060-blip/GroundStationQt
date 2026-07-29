#include <QApplication>
#include "GroundStationWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Land-Air Ground Station");
    QApplication::setOrganizationName("Codex");

    GroundStationWindow window;
    window.showFullScreen();

    return app.exec();
}


#include "configwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kute-config"));
    app.setApplicationVersion(QStringLiteral(KUTE_VERSION));

    Kute::ConfigWindow win;
    win.show();
    return app.exec();
}

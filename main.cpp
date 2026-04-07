#include <QApplication>
#include <QFile>

#include "main_window.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    Q_INIT_RESOURCE(resources);

    QFile styleFile(":/styles/oscilla.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(styleFile.readAll());
        styleFile.close();
    }

    oscilla::MainWindow window;
    window.show();
    return QApplication::exec();
}

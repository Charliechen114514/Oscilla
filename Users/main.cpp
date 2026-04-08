#include <QApplication>
#include <QFile>

#include "ovamainwindow.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);

    // Load application stylesheet
    QFile styleFile(":/styles/ova.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        a.setStyleSheet(styleFile.readAll());
        styleFile.close();
    }

    auto *w = new OVAMainWindow();
    w->show();
    return QApplication::exec();
}

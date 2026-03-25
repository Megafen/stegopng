#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Главное окно не содержит логики стеганографии: оно только управляет UI
    // и вызывает StegoEngine для прикладных операций.
    MainWindow window;
    window.show();

    return app.exec();
}

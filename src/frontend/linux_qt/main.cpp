#include <QApplication>

#include "main_window.hpp"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("Astral Overlay");
    app.setApplicationDisplayName("Astral Overlay");

    astral::MainWindow window;
    window.show();

    return app.exec();
}

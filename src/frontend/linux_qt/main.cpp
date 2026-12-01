#include <QApplication>
#include <QIcon>

#include "main_window.hpp"

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    app.setApplicationName("Astral Overlay");
    app.setApplicationDisplayName("Astral Overlay");
    app.setWindowIcon(QIcon::fromTheme("astral-overlay", QIcon(":/astral-overlay.png")));

    astral::MainWindow window;
    window.show();

    return app.exec();
}

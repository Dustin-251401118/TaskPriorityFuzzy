#include <QApplication>
#include "MainWindow.h"
#include "Theme.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("TaskPriorityFuzzy");  // menentukan folder data
    app.setOrganizationName("USU-ILK3107");
    Tema::terapkan(app);
    MainWindow window;
    app.setWindowIcon(window.windowIcon());
    window.show();
    return app.exec();
}

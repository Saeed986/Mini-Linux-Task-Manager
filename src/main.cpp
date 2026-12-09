#include <QApplication>
#include <QMainWindow>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);

    QMainWindow mainWindow;
    mainWindow.setWindowTitle("Linux Mini Task Manager");
    mainWindow.resize(960, 640);
    mainWindow.show();

    return application.exec();
}

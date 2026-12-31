#include "terminal.h"
#include <QDBusConnection>

// Expose only application menu actions. Shell input stays private.
class ApplicationMenu : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.glacier.Terminal")
    Terminal *window;

  public:
    explicit ApplicationMenu(Terminal *parent) : QObject(parent), window(parent) {}
  public slots:
    void Preferences() { QTimer::singleShot(0, window, &Terminal::preferences); }
    void Minimize() {
        if (!QApplication::activeModalWidget())
            window->showMinimized();
    }
    void About() {
        if (QApplication::activeModalWidget())
            return;
        QTimer::singleShot(0, window, [this] {
            QMessageBox::about(window, "About Terminal", "Glacier Terminal\nDebian • Qt 6 • QTermWidget");
        });
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setOrganizationName("Glacier");
    app.setApplicationName("Terminal");
    app.setDesktopFileName("org.kde.konsole");
    app.setWindowIcon(QIcon::fromTheme("glacier-terminal"));
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"workdir", "Initial directory", "folder", QDir::homePath()});
    parser.process(app);
    auto dir = parser.value("workdir");
    if (!QFileInfo(dir).isDir())
        return 2;
    auto window = new Terminal(QDir(dir).absolutePath());
    auto bus = QDBusConnection::sessionBus();
    if (bus.registerService("org.glacier.Terminal.p" + QString::number(app.applicationPid())))
        bus.registerObject("/Menu", new ApplicationMenu(window), QDBusConnection::ExportAllSlots);
    window->show();
    return app.exec();
}

#include "terminal.moc"

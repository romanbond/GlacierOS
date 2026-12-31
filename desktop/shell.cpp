#include "widgets.h"
#include <KGlobalAccel>
#include <LayerShellQt/Shell>
#include <LayerShellQt/Window>
#include <QtDBus>
#include <QtWidgets>

class Overlay final : public QWidget {
  public:
    explicit Overlay(const QString &view) : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint) {
        setObjectName(view);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_DeleteOnClose);
        resize(QGuiApplication::primaryScreen()->size());
        if (QGuiApplication::platformName() == "wayland") {
            winId();
            using Layer = LayerShellQt::Window;
            auto layer = Layer::get(windowHandle());
            layer->setScope("glacier-" + view);
            layer->setLayer(Layer::LayerOverlay);
            layer->setKeyboardInteractivity(Layer::KeyboardInteractivityExclusive);
            layer->setExclusiveZone(-1);
            layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorLeft));
        }
        new QShortcut(QKeySequence(Qt::Key_Escape), this, [this] { hide(); });
    }
    void mousePressEvent(QMouseEvent *event) override {
        if (!childAt(event->pos()))
            hide();
    }
    void hideEvent(QHideEvent *event) override {
        QWidget::hideEvent(event);
        deleteLater();
    }
};

class Shell final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.glacier.Shell")
    QPointer<Overlay> overlay;
    void toggle(const QString &name, QString query = {}) {
        if (overlay) {
            bool same = overlay->objectName() == name;
            overlay->hide();
            overlay.clear();
            if (same && query.isEmpty())
                return;
        }
        overlay = new Overlay(name);
        QWidget *widget = nullptr;
        if (name == "search")
            widget = createSearch(overlay, query);
        else if (name == "stack" || name == "apps" || name == "documents")
            widget = createStack(overlay, name);
        else
            widget = createDashboard(overlay);
        auto shadow = new QGraphicsDropShadowEffect(widget);
        shadow->setBlurRadius(28);
        shadow->setOffset(0, 7);
        shadow->setColor(QColor(0, 0, 0, 155));
        if (name != "dashboard")
            widget->setGraphicsEffect(shadow);
        overlay->show();
    }
    void accelerator(QString name, QString key, std::function<void()> task) {
        auto action = new QAction(name, this);
        action->setObjectName(name);
        connect(action, &QAction::triggered, this, task);
        if (!KGlobalAccel::setGlobalShortcut(action, QKeySequence(key)))
            qWarning() << "Shortcut unavailable:" << key;
    }
    static void launchApp(QString program, QStringList args = {}) {
        // A menu restart must never end an application or its unsaved documents.
        QStringList unit{"--user",
                         "--collect",
                         "--quiet",
                         "--slice=app.slice",
                         "--service-type=exec",
                         "--working-directory=" + QDir::homePath(),
                         "--",
                         program};
        QProcess::startDetached("/usr/bin/systemd-run", unit + args);
    }
    void effect(QString name) {
        if (overlay)
            overlay->hide();
        auto call = QDBusMessage::createMethodCall("org.kde.kglobalaccel", "/component/kwin",
                                                   "org.kde.kglobalaccel.Component", "invokeShortcut");
        call << name;
        QDBusConnection::sessionBus().asyncCall(call);
    }

  public:
    Shell() {
        accelerator("Search", "Meta+Space", [this] { Search(); });
        accelerator("Dashboard", "F12", [this] { Dashboard(); });
        accelerator("Spaces", "F8", [this] { Spaces(); });
        accelerator("Expose", "F9", [this] { Expose(); });
        accelerator("Application Windows", "F10", [this] { effect("ExposeClassCurrentDesktop"); });
        accelerator("Desktop", "F11", [this] { effect("Show Desktop"); });
    }
  public slots:
    void About() { launchApp(QCoreApplication::applicationFilePath(), {"--about"}); }
    void Preferences() { launchApp(QDir::homePath() + "/.local/bin/glacier-core", {"preferences"}); }
    void DockSettings() {
        launchApp(QDir::homePath() + "/.local/bin/glacier-core", {"preferences", "dock"});
    }
    void Monitor() { launchApp(QDir::homePath() + "/.local/bin/glacier-suite", {"monitor"}); }
    void Terminal() { launchApp(QDir::homePath() + "/.local/bin/glacier-terminal", QStringList{}); }
    void Browser() { launchApp(QDir::homePath() + "/.local/bin/glacier-suite", {"browser"}); }
    void Dashboard() { toggle("dashboard"); }
    void Search() { toggle("search"); }
    void Find(const QString &text) { toggle("search", text.left(128)); }
    void Stack() { toggle("stack"); }
    void AppStack() { toggle("apps"); }
    void DocStack() { toggle("documents"); }
    void Finder(const QString &action) {
        const auto home = QDir::homePath();
        const QMap<QString, QString> paths{{"Home", home},
                                           {"Computer", "/"},
                                           {"Desktop", home + "/Desktop"},
                                           {"Documents", home + "/Documents"},
                                           {"Downloads", home + "/Downloads"},
                                           {"Applications", "finder:Applications"},
                                           {"Utilities", "finder:Utilities"}};
        const QStringList requests{"NewFolder", "GoTo",    "Find", "Icons",
                                   "List",      "Columns", "Flow", "About"};
        if (paths.contains(action) || requests.contains(action))
            launchApp(home + "/.local/bin/glacier-core", {"files", paths.value(action, home), action});
        else if (action == "Network")
            launchApp("/usr/bin/dolphin", {"remote:/"});
        else if (action == "Expose")
            Expose();
        else if (action == "Preferences")
            Preferences();
        else if (action == "Search")
            Search();
    }
    void Expose() { effect("ExposeAll"); }
    void Spaces() { effect("Grid View"); }
    void Dismiss() {
        if (overlay)
            overlay->hide();
    }
    void Downloads() {
        auto dir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
        auto core = QDir::homePath() + "/.local/bin/glacier-core";
        if (QFileInfo(core).isExecutable())
            QProcess::startDetached(core, {"files", dir});
        else
            QProcess::startDetached("/usr/bin/dolphin", {dir});
    }
    void Trash() { QProcess::startDetached("/usr/bin/dolphin", {"trash:/"}); }
};

int main(int argc, char **argv) {
    const bool about = argc == 2 && QByteArray(argv[1]) == "--about";
    if (!about)
        LayerShellQt::Shell::useLayerShell();
    QApplication app(argc, argv);
    // Only the shell needs layer surfaces. Children need normal managed Wayland windows.
    qunsetenv("QT_WAYLAND_SHELL_INTEGRATION");
    if (about) {
        QMessageBox dialog;
        dialog.setWindowTitle("About This Computer");
        dialog.setText("<h2>Glacier OS</h2>");
        dialog.setInformativeText(QSysInfo::prettyProductName() + "\nLinux " + QSysInfo::kernelVersion() +
                                  "\n" + QSysInfo::currentCpuArchitecture() + "  •  " +
                                  QString::number(QThread::idealThreadCount()) + " logical processors");
        dialog.setIconPixmap(QIcon::fromTheme("glacier-gallery").pixmap(64));
        dialog.exec();
        return 0;
    }
    app.setQuitOnLastWindowClosed(false);
    app.setApplicationName("glacier-shell");
    app.setApplicationDisplayName("Glacier");
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerService("org.glacier.Shell"))
        return 1;
    Shell shell;
    if (!bus.registerObject("/Shell", &shell, QDBusConnection::ExportAllSlots))
        return 2;
    return app.exec();
}
#include "shell.moc"

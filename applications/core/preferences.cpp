#include "window.h"
#include <QtDBus>

namespace Glacier {
namespace {
struct Pane {
    QString name, key, image;
};
const QList<QPair<QString, QList<Pane>>> groups = {
    {"Personal",
     {{"Appearance", "colors", "preferences-desktop-color"},
      {"Desktop &\nWallpaper", "wallpaper", "preferences-desktop-wallpaper"},
      {"Dock", "dock", "glacier-files"},
      {"Exposé &\nSpaces", "kwin_virtualdesktops", "preferences-desktop-virtual"},
      {"Language &\nRegion", "regionandlang", "preferences-desktop-locale"},
      {"Search", "baloofile", "system-search"},
      {"Notifications", "notifications", "preferences-desktop-notification"}}},
    {"Hardware",
     {{"Displays", "kscreen", "video-display"},
      {"Keyboard", "keyboard", "input-keyboard"},
      {"Mouse", "mouse", "input-mouse"},
      {"Trackpad", "touchpad", "input-touchpad"},
      {"Sound", "pulseaudio", "audio-volume-high"},
      {"Tablet", "tablet", "input-tablet"},
      {"Energy Saver", "powerdevilprofilesconfig", "battery"}}},
    {"Internet & Applications",
     {{"Network", "networkmanagement", "network-wired"},
      {"Folders", "desktoppaths", "folder-remote"},
      {"Default Apps", "componentchooser", "preferences-desktop-default-applications"}}},
    {"System",
     {{"Accounts", "users", "system-users"},
      {"Date & Time", "clock", "preferences-system-time"},
      {"Startup", "autostart", "system-run"},
      {"Accessibility", "access", "preferences-desktop-accessibility"},
      {"Shortcuts", "keys", "preferences-desktop-keyboard-shortcuts"},
      {"Fonts", "fonts", "preferences-desktop-font"},
      {"Effects", "kwin_effects", "preferences-desktop-effects"}}}};
class Preferences final : public Window {
    QStackedWidget *pages = new QStackedWidget;
    QList<QToolButton *> panes;
    QLineEdit *filter;
    QAction *back, *forward;
    QString invoke(QString js) {
        if (QGuiApplication::platformName() == "offscreen")
            return {};
        QDBusInterface shell("org.kde.plasmashell", "/PlasmaShell", "org.kde.PlasmaShell");
        QDBusReply<QString> result =
            shell.call("evaluateScript", "panels().forEach(p=>p.widgets().forEach(w=>{if(w.type==='org."
                                         "glacier.dock'){w.currentConfigGroup=['General'];" +
                                             js + "}}))");
        if (!result.isValid())
            problem(result.error().message());
        return result.value().trimmed();
    }
    void showAll() {
        back->setEnabled(false);
        pages->setCurrentIndex(0);
        setWindowTitle("System Preferences");
        filter->clear();
    }
    void showDock() {
        forward->setEnabled(false);
        back->setEnabled(true);
        pages->setCurrentIndex(1);
        setWindowTitle("Dock");
    }
    void open(QString key) {
        if (key == "dock") {
            showDock();
            return;
        }
        if (!QProcess::startDetached("/usr/bin/systemsettings", {"kcm_" + key}))
            problem("Cannot open System Settings.");
    }

  public:
    explicit Preferences(QString initial) : Window("System Preferences", 734, 517) {
        toolbar();
        auto view = menuBar()->addMenu("&View");
        back = action(view, "Back", QKeySequence("Alt+Left"), [this] {
            showAll();
            forward->setEnabled(true);
        });
        forward = action(view, "Forward", QKeySequence("Alt+Right"), [this] { showDock(); });
        forward->setEnabled(false);
        tool(back, "◀");
        tool(forward, "▶");
        bar->addSeparator();
        tool(action(view, "Show All", QKeySequence("Ctrl+L"), [this] { showAll(); }), "Show All");
        stretch();
        filter = search("Search");
        action(file, "All KDE Settings…", {},
               [] { QProcess::startDetached("/usr/bin/systemsettings", QStringList{}); });
        setCentralWidget(pages);
        auto all = new QWidget;
        pages->addWidget(all);
        auto layout = new QVBoxLayout(all);
        layout->setSpacing(0);
        layout->setContentsMargins(0, 0, 0, 0);
        int row = 0;
        for (const auto &section : groups) {
            auto frame = new QFrame;
            frame->setObjectName("band");
            frame->setStyleSheet(
                QString("#band{background:%1;border-bottom:1px solid #c4c4c4;} QLabel{font:bold 13px 'Noto "
                        "Sans';} QToolButton{border:none;font:12px 'Noto Sans';} "
                        "QToolButton:hover,QToolButton:focus{background:#c5ddfa;border-radius:7px;} "
                        "QToolButton:disabled{color:#929292;}")
                    .arg(row++ % 2 ? "#e7e7e7" : "#f4f4f4"));
            auto grid = new QGridLayout(frame);
            grid->setContentsMargins(10, 5, 10, 4);
            grid->setSpacing(0);
            grid->addWidget(new QLabel(section.first), 0, 0, 1, 7);
            int col = 0;
            for (auto pane : section.second) {
                auto b = new QToolButton;
                auto ico = QIcon::fromTheme(pane.image, icon("preferences-system"));
                b->setIcon(ico);
                b->setIconSize({47, 47});
                b->setText(QString(pane.name).replace("&", "&&"));
                b->setAccessibleName(QString(pane.name).replace('\n', ' '));
                b->setFocusPolicy(Qt::StrongFocus);
                b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
                b->setFixedSize(98, 87);
                b->setObjectName(pane.key);
                panes << b;
                grid->addWidget(b, 1, col++, Qt::AlignCenter);
                connect(b, &QToolButton::clicked, this, [this, pane] { open(pane.key); });
                action(view, QString(pane.name).replace("&", "&&").replace('\n', ' '), {}, [this, pane] { open(pane.key); });
            }
            for (int i = 0; i < 7; i++)
                grid->setColumnStretch(i, 1);
            layout->addWidget(frame);
        }
        auto dock = new QWidget;
        pages->addWidget(dock);
        auto v = new QVBoxLayout(dock);
        v->setContentsMargins(110, 55, 110, 65);
        auto head = new QLabel("<b>Dock</b>");
        head->setStyleSheet("font-size:21px;");
        v->addWidget(head);
        auto state =
            invoke("print([w.readConfig('magnify',true),w.readConfig('bounce',true),p.hiding].join(','));")
                .split(',');
        QStringList names = {"Magnify icons under the pointer", "Animate opening applications",
                             "Automatically hide and show the Dock"};
        for (int i = 0; i < 3; i++) {
            auto box = new QCheckBox(names[i]);
            box->setChecked(i == 2 ? state.value(2) == "autohide" : state.value(i) != "false");
            v->addWidget(box);
            connect(box, &QCheckBox::toggled, this, [this, i](bool on) {
                if (i == 2)
                    invoke(on ? "p.hiding='autohide';" : "p.hiding='none';");
                else
                    invoke(QString("w.writeConfig('%1',%2);")
                               .arg(i ? "bounce" : "magnify", on ? "true" : "false"));
            });
        }
        v->addStretch();
        connect(filter, &QLineEdit::textChanged, this, [this](QString text) {
            if (!text.isEmpty() && pages->currentIndex() != 0) {
                pages->setCurrentIndex(0);
                back->setEnabled(false);
                setWindowTitle("System Preferences");
            }
            for (auto b : panes)
                b->setEnabled(
                    (b->text().replace('\n', ' ') + b->objectName()).contains(text, Qt::CaseInsensitive));
        });
        connect(filter, &QLineEdit::returnPressed, this, [this] {
            for (auto b : panes)
                if (b->isEnabled()) {
                    b->click();
                    break;
                }
        });
        finish();
        showAll();
        if (initial == "dock")
            showDock();
    }
};
} // namespace
Window *preferences(QString initial) {
    return new Preferences(initial);
}
} // namespace Glacier

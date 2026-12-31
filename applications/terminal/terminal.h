#pragma once
#include <QtWidgets>
#include <pwd.h>
#include <qtermwidget.h>
#include <unistd.h>

// Each terminal page owns its process, scrollback and display settings.
struct Profile {
    QString name, ink, paper;
    QString face = QFontDatabase::families().contains("Menlo") ? "Menlo" : "DejaVu Sans Mono";
    int size = 11, columns = 80, rows = 24, history = 10000, cursor = 0;
    bool blink = false, bold = true, confirm = true, scroll = true, classic = true, sameDir = true;
    QString shell;
    QFont font() const {
        QFont f(face);
        f.setStyleHint(QFont::Monospace);
        f.setPixelSize(size);
        return f;
    }
};
static const QList<Profile> &defaults() {
    static const QList<Profile> entries{
        {"Basic", "#000000", "#ffffff"},    {"Grass", "#fff0a5", "#13733f"},
        {"Homebrew", "#23ff18", "#000000"}, {"Man Page", "#141414", "#fffde1"},
        {"Novel", "#392916", "#dfdbc3"},    {"Ocean", "#ffffff", "#224fbc"},
        {"Pro", "#f2f2f2", "#171717"},      {"Red Sands", "#f3d3b5", "#7a261b"}};
    return entries;
}
struct Preferences {
    QList<Profile> profiles;
    int initial = 0;
    bool alwaysTabs = false;
    void transfer(bool save) {
        QSettings s;
        if (!save)
            profiles.clear();
        if (save)
            s.beginWriteArray("profiles", profiles.size());
        int count = save ? profiles.size() : s.beginReadArray("profiles");
        for (int i = 0; i < count; ++i) {
            s.setArrayIndex(i);
            if (!save)
                profiles.append(defaults().value(i, defaults().first()));
            auto &p = profiles[i];
            auto field = [&](QString name, auto &v) {
                if (save)
                    s.setValue(name, v);
                else
                    v = s.value(name, v).template value<std::decay_t<decltype(v)>>();
            };
            field("name", p.name);
            field("text", p.ink);
            field("background", p.paper);
            field("font", p.face);
            field("size", p.size);
            field("columns", p.columns);
            field("rows", p.rows);
            field("history", p.history);
            field("cursor", p.cursor);
            field("blink", p.blink);
            field("bold", p.bold);
            field("confirm", p.confirm);
            field("scroll", p.scroll);
            field("classic", p.classic);
            field("directory", p.sameDir);
            field("shell", p.shell);
            p.cursor = qBound(0, p.cursor, 2);
            p.history = qBound(0, p.history, 1000000);
            p.size = qBound(8, p.size, 40);
            p.columns = qBound(20, p.columns, 400);
            p.rows = qBound(5, p.rows, 150);
        }
        s.endArray();
        if (profiles.isEmpty())
            profiles = defaults();
        if (save) {
            s.setValue("startup", initial);
            s.setValue("tabs", alwaysTabs);
            s.sync();
        } else {
            initial = qBound(0, s.value("startup", 0).toInt(), int(profiles.size() - 1));
            alwaysTabs = s.value("tabs", false).toBool();
        }
    }
};

static QString shellPath(const Profile &p) {
    if (!p.shell.isEmpty())
        return p.shell;
    auto user = getpwuid(getuid());
    return user && user->pw_shell && *user->pw_shell ? QFile::decodeName(user->pw_shell) : "/bin/bash";
}

class Settings final : public QDialog {
    QListWidget *list = new QListWidget;
    QFontComboBox *font = new QFontComboBox;
    QSpinBox *size = new QSpinBox, *cols = new QSpinBox, *rows = new QSpinBox, *history = new QSpinBox;
    QLineEdit *shell = new QLineEdit;
    QComboBox *cursor = new QComboBox;
    QCheckBox *blink = new QCheckBox("Blink cursor"),
              *bold = new QCheckBox("Use bright colors for bold text"),
              *confirm = new QCheckBox("Confirm pasting multiple lines"),
              *scroll = new QCheckBox("Show scroll bar"),
              *classic = new QCheckBox("Use the classic prompt in Bash"),
              *sameDir = new QCheckBox("Open new tabs in the current folder"),
              *always = new QCheckBox("Always show tab bar");
    QLabel *preview = new QLabel("  Terminal   AaBbCc  0123456789  $");
    QPushButton *ink = new QPushButton, *paper = new QPushButton;
    int current = -1;
    void swatch(QPushButton *b, QString c) {
        b->setProperty("color", c);
        b->setStyleSheet("background:" + c + ";border:1px solid #818181;border-radius:3px;");
        preview->setStyleSheet("border:1px solid #888;color:" + ink->property("color").toString() +
                               ";background:" + paper->property("color").toString() + ";");
    }
    void store() {
        if (current < 0)
            return;
        auto &p = value.profiles[current];
        p.face = font->currentFont().family();
        p.size = size->value();
        p.columns = cols->value();
        p.rows = rows->value();
        p.history = history->value();
        p.cursor = cursor->currentIndex();
        p.blink = blink->isChecked();
        p.bold = bold->isChecked();
        p.ink = ink->property("color").toString();
        p.paper = paper->property("color").toString();
        p.scroll = scroll->isChecked();
        p.classic = classic->isChecked();
        p.sameDir = sameDir->isChecked();
        p.confirm = confirm->isChecked();
        p.shell = shell->text().trimmed();
        value.alwaysTabs = always->isChecked();
    }
    void select(int index) {
        store();
        current = index;
        if (index < 0)
            return;
        auto &p = value.profiles[index];
        font->setCurrentFont(p.font());
        size->setValue(p.size);
        cols->setValue(p.columns);
        rows->setValue(p.rows);
        history->setValue(p.history);
        cursor->setCurrentIndex(p.cursor);
        blink->setChecked(p.blink);
        bold->setChecked(p.bold);
        swatch(ink, p.ink);
        swatch(paper, p.paper);
        scroll->setChecked(p.scroll);
        classic->setChecked(p.classic);
        sameDir->setChecked(p.sameDir);
        confirm->setChecked(p.confirm);
        shell->setText(p.shell);
    }
    void redraw() {
        for (int i = 0; i < list->count(); i++) {
            auto &p = value.profiles[i];
            auto item = list->item(i);
            item->setText(p.name + (value.initial == i ? "   • Default" : ""));
            QPixmap icon(40, 31);
            icon.fill(QColor(p.paper));
            QPainter paint(&icon);
            paint.setPen(QColor(p.ink));
            paint.setFont(QFont(p.face, 10));
            paint.drawText(icon.rect(), Qt::AlignCenter, "Aa");
            item->setIcon(icon);
        }
    }

  public:
    int selected() const { return current; }
    Preferences value;
    Settings(const Preferences &cfg, QWidget *parent) : QDialog(parent), value(cfg) {
        setWindowTitle("Terminal Preferences");
        setObjectName("Terminal Preferences");
        auto layout = new QVBoxLayout(this);
        auto content = new QHBoxLayout;
        layout->addLayout(content, 1);
        auto sidebar = new QVBoxLayout;
        content->addLayout(sidebar);
        sidebar->addWidget(new QLabel("<b>Settings</b>"));
        sidebar->addWidget(list);
        list->setFixedWidth(194);
        list->setIconSize({40, 31});
        list->setSpacing(2);
        list->setAccessibleName("Settings profiles");
        for (auto &p : value.profiles)
            list->addItem(p.name);
        auto buttons = new QHBoxLayout;
        sidebar->addLayout(buttons);
        auto add = new QPushButton("+"), remove = new QPushButton("−"), def = new QPushButton("Default");
        for (auto b : {add, remove, def})
            buttons->addWidget(b);
        add->setAccessibleName("Duplicate profile");
        remove->setAccessibleName("Remove custom profile");
        add->setFixedWidth(34);
        remove->setFixedWidth(34);
        auto tabs = new QTabWidget;
        content->addWidget(tabs, 1);
        auto page = [tabs](QString name) {
            auto panel = new QWidget;
            auto form = new QFormLayout(panel);
            form->setContentsMargins(18, 24, 18, 18);
            form->setVerticalSpacing(13);
            tabs->addTab(panel, name);
            return form;
        };
        auto text = page("Text");
        font->setFontFilters(QFontComboBox::MonospacedFonts);
        size->setRange(8, 40);
        size->setSuffix(" px");
        auto fonts = new QHBoxLayout;
        fonts->addWidget(font);
        fonts->addWidget(size);
        text->addRow("Font", fonts);
        preview->setFixedHeight(66);
        text->addRow(preview);
        auto refresh = [this] {
            auto f = font->currentFont();
            f.setPixelSize(size->value());
            preview->setFont(f);
        };
        connect(font, &QFontComboBox::currentFontChanged, this, refresh);
        connect(size, &QSpinBox::valueChanged, this, refresh);
        for (auto b : {ink, paper}) {
            b->setFixedSize(60, 23);
            b->setAccessibleName(b == ink ? "Text color" : "Background color");
            connect(b, &QPushButton::clicked, this, [this, b] {
                auto c = QColorDialog::getColor(QColor(b->property("color").toString()), this,
                                                b->accessibleName());
                if (c.isValid()) {
                    swatch(b, c.name());
                    store();
                    redraw();
                }
            });
        }
        text->addRow("Text color", ink);
        text->addRow(bold);
        cursor->addItems({"Block", "Underline", "Vertical bar"});
        text->addRow("Cursor", cursor);
        text->addRow(blink);
        auto window = page("Window");
        window->addRow("Background", paper);
        cols->setRange(20, 400);
        rows->setRange(5, 150);
        window->addRow("Columns", cols);
        window->addRow("Rows", rows);
        window->addRow(scroll);
        window->addRow(always);
        always->setChecked(cfg.alwaysTabs);
        auto launch = page("Shell");
        shell->setPlaceholderText("Default login shell");
        launch->addRow("Shell path", shell);
        launch->addRow(classic);
        launch->addRow(sameDir);
        launch->addRow(new QLabel("Shell changes apply to new sessions."));
        auto keyboard = page("Keyboard");
        keyboard->addRow(confirm);
        keyboard->addRow(new QLabel(
            "Ctrl+Shift+T     New tab\nCtrl+Shift+W    Close tab\nCtrl+Shift+C     Copy\nCtrl+Shift+V     "
            "Paste\nCtrl+Page Up   Previous tab\nCtrl+Page Down   Next tab"));
        auto advanced = page("Advanced");
        history->setRange(0, 1000000);
        history->setSingleStep(1000);
        advanced->addRow("Scrollback lines", history);
        auto restore = new QPushButton("Restore Original Settings");
        advanced->addRow(restore);
        auto actions = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        layout->addWidget(actions);
        connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(actions, &QDialogButtonBox::accepted, this, [this] {
            store();
            for (auto &p : value.profiles) {
                QFileInfo file(shellPath(p));
                if (!file.isAbsolute() || !file.isFile() || !file.isExecutable()) {
                    QMessageBox::warning(this, "Shell", p.name + " needs an executable shell path.");
                    return;
                }
            }
            accept();
        });
        connect(list, &QListWidget::currentRowChanged, this, [this, remove, restore](int i) {
            select(i);
            remove->setEnabled(i >= defaults().size());
            restore->setEnabled(i >= 0 && i < defaults().size());
        });
        connect(add, &QPushButton::clicked, this, [this] {
            auto name = QInputDialog::getText(this, "New Settings", "Profile name").trimmed();
            if (name.isEmpty())
                return;
            store();
            auto p = value.profiles[current];
            p.name = name;
            value.profiles << p;
            list->addItem(name);
            redraw();
            list->setCurrentRow(list->count() - 1);
        });
        connect(remove, &QPushButton::clicked, this, [this] {
            if (current < defaults().size())
                return;
            int i = current;
            current = -1;
            if (value.initial == i)
                value.initial = 0;
            else if (value.initial > i)
                --value.initial;
            value.profiles.removeAt(i);
            delete list->takeItem(i);
            list->setCurrentRow(0);
            redraw();
        });
        connect(def, &QPushButton::clicked, this, [this] {
            value.initial = current;
            redraw();
        });
        connect(restore, &QPushButton::clicked, this, [this] {
            int i = current;
            value.profiles[i] = defaults()[i];
            current = -1;
            select(i);
            redraw();
        });
        redraw();
        list->setCurrentRow(cfg.initial);
        refresh();
        resize(690, 472);
    }
};

class Page final : public QTermWidget {
  public:
    Profile profile;
    QString program;
    explicit Page(const Profile &p, QString dir) : QTermWidget(0, nullptr) {
        setAccessibleName("Terminal session");
        setWorkingDirectory(dir);
        auto path = shellPath(p);
        program = QFileInfo(path).fileName();
        setShellProgram(path);
        if (program == "bash" && p.classic)
            setArgs({"--rcfile",
                     QCoreApplication::applicationDirPath() + "/../share/glacier-terminal/bashrc", "-i"});
        setTerminalSizeHint(false);
        setMargin(4);

        apply(p);
    }
    void apply(const Profile &p) {
        if (profile.name.isEmpty() || profile.history != p.history)
            setHistorySize(p.history);
        profile = p;
        setTerminalFont(p.font());
        setBlinkingCursor(p.blink);
        setKeyboardCursorShape(KeyboardCursorShape(p.cursor));
        setConfirmMultilinePaste(p.confirm);
        setBoldIntense(p.bold);
        setScrollBarPosition(p.scroll ? QTermWidgetInterface::ScrollBarRight
                                      : QTermWidgetInterface::NoScrollBar);
        // QTermWidget accepts a full path. Keep each palette private and read it synchronously.
        QTemporaryDir temp;
        if (!temp.isValid())
            return;
        auto file = temp.filePath(QColor(p.paper).name().mid(1) + QColor(p.ink).name().mid(1) + ".colorscheme");
        QFile::copy(QCoreApplication::applicationDirPath() + "/../share/glacier-terminal/Basic.colorscheme",
                    file);
        QSettings palette(file, QSettings::IniFormat);
        for (QString suffix : QStringList{"", "Intense", "Faint"}) {
            palette.setValue("Background" + suffix + "/Color", QColor(p.paper));
            palette.setValue("Foreground" + suffix + "/Color", QColor(p.ink));
        }
        palette.sync();
        setColorScheme(file);
    }
    bool busy() {
        int pg = getForegroundProcessId();
        return pg > 0 && pg != getShellPID();
    }
    QString directory() {
        auto path = QFileInfo("/proc/" + QString::number(getShellPID()) + "/cwd").symLinkTarget();
        return path.isEmpty() ? QDir::homePath() : path;
    }
};

class Terminal final : public QMainWindow {
    Preferences config;
    QTabWidget *tabs = new QTabWidget;
    Page *page() const { return static_cast<Page *>(tabs->currentWidget()); }
    void updateCaption() {
        auto p = page();
        if (!p)
            return;
        auto dir = p->directory();
        QString title = (dir == QDir::homePath() ? "~" : QFileInfo(dir).fileName()) + " — " + p->program;
        tabs->setTabText(tabs->currentIndex(), title.replace("&", "&&"));
        setWindowTitle(QString("%1 — %2×%3")
                           .arg(title.replace("&&", "&"))
                           .arg(p->screenColumnsCount())
                           .arg(p->screenLinesCount()));
    }
    void fit(int columns, int rows) {
        auto p = page();
        if (!p || isMaximized() || isFullScreen())
            return;
        QFontMetrics fm(p->profile.font());
        const QSize cell(fm.horizontalAdvance('M'), fm.height());
        auto limit = screen()->availableGeometry().size() - QSize(14, 40);
        for (int attempt = 0; attempt < 4; attempt++) {
            auto delta = QSize((columns - p->screenColumnsCount()) * cell.width(),
                               (rows - p->screenLinesCount()) * cell.height());
            if (delta.isNull())
                break;
            resize((size() + delta).boundedTo(limit).expandedTo(QSize(230, 130)));
            layout()->activate();
        }
        updateCaption();
    }
    void refreshBar() {
        bool show = config.alwaysTabs || tabs->count() > 1;
        tabs->cornerWidget()->setVisible(show);
        tabs->tabBar()->setVisible(show);
        if (tabs->layout())
            tabs->layout()->activate();
    }
    void add(const Profile &p, QString dir) {
        auto term = new Page(p, dir);
        tabs->setCurrentIndex(tabs->addTab(term, term->program));
        auto closeButton = new QToolButton;
        closeButton->setAccessibleName("Close tab");
        closeButton->setText("×");
        closeButton->setFixedSize(16, 16);
        closeButton->setStyleSheet("QToolButton{color:#525252;font:bold 14px 'DejaVu "
                                   "Sans';border:none;border-radius:4px;background:transparent} "
                                   "QToolButton:hover{background:#888;color:white}");
        tabs->tabBar()->setTabButton(tabs->indexOf(term), QTabBar::LeftSide, closeButton);
        connect(closeButton, &QToolButton::clicked, term, [this, term] { closePage(tabs->indexOf(term)); });
        connect(term, &QTermWidget::finished, this, [this, term] { remove(term); });
        connect(term, &QTermWidget::titleChanged, this, [this] { updateCaption(); });
        refreshBar();
        term->setFocus();
        QTimer::singleShot(0, term, [this, term] {
            if (term == page())
                fit(term->profile.columns, term->profile.rows);
            term->startShellProgram();
            updateCaption();
        });
    }
    void remove(Page *p) {
        const bool resizeAfter = tabs->count() == 2 && !config.alwaysTabs;
        auto previous = page();
        int columns = previous ? previous->screenColumnsCount() : 0;
        int rows = previous ? previous->screenLinesCount() : 0;
        int i = tabs->indexOf(p);
        if (i < 0)
            return;
        tabs->removeTab(i);
        p->deleteLater();
        if (!tabs->count()) {
            if (auto modal = QApplication::activeModalWidget())
                modal->close();
            close();
            return;
        }
        refreshBar();
        page()->setFocus();
        updateCaption();
        if (resizeAfter && columns > 0 && rows > 0)
            fit(columns, rows);
    }
    bool confirm() {
        return QMessageBox::question(
                   this, "Close Terminal", "A command is still running. Close the session?",
                   QMessageBox::Cancel | QMessageBox::Close, QMessageBox::Cancel) == QMessageBox::Close;
    }
    void closePage(int i) {
        auto p = static_cast<Page *>(tabs->widget(i));
        if (p && (!p->busy() || confirm()) && tabs->indexOf(p) >= 0)
            remove(p);
    }
    void changeFont(int direction) {
        auto profile = page()->profile;
        profile.size = qBound(8, profile.size + direction, 40);
        page()->apply(profile);
        fit(profile.columns, profile.rows);
    }

  protected:
    void closeEvent(QCloseEvent *event) override {
        for (int i = 0; i < tabs->count(); ++i)
            if (static_cast<Page *>(tabs->widget(i))->busy()) {
                if (!confirm()) {
                    event->ignore();
                    return;
                }
                break;
            }
        event->accept();
    }

  public:
    explicit Terminal(QString dir) {
        config.transfer(false);
        setAttribute(Qt::WA_DeleteOnClose);
        setCentralWidget(tabs);
        tabs->setDocumentMode(true);
        tabs->setMovable(true);
        auto plus = new QToolButton;
        plus->setText("+");
        plus->setAccessibleName("New tab");
        plus->setToolTip("New Tab");
        plus->setFixedSize(23, 23);
        plus->setStyleSheet("QToolButton{color:#393939;font:bold 16px 'DejaVu "
                            "Sans';border:none;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 "
                            "#888,stop:1 #ccc)} QToolButton:pressed{background:#888}");
        connect(plus, &QToolButton::clicked, this, &Terminal::newTab);
        tabs->setCornerWidget(plus);
        auto bar = tabs->tabBar();
        bar->setExpanding(true);
        bar->setDrawBase(false);
        bar->setStyleSheet(
            "QTabBar{background:#aaa} QTabBar::tab{min-width:88px;height:23px;padding:0 6px;"
            "color:#202020;font-size:12px;border-right:1px solid #797979;border-bottom:1px solid #666;"
            "background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #888,stop:1 #bcbcbc)}"
            "QTabBar::tab:selected{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #c2c2c2,stop:1 "
            "#f4f4f4)}");

        connect(tabs, &QTabWidget::currentChanged, this, [this] { updateCaption(); });
        connect(bar, &QTabBar::tabBarDoubleClicked, this, [this](int i) {
            if (i < 0)
                newTab();
        });
        auto shell = menuBar()->addMenu("&Shell");
        auto edit = menuBar()->addMenu("&Edit");
        auto view = menuBar()->addMenu("&View");
        auto window = menuBar()->addMenu("&Window");
        auto help = menuBar()->addMenu("&Help");
        auto action = [this](QMenu *menu, QString title, QString key, std::function<void()> invoke) {
            auto a = menu->addAction(title);
            a->setShortcut(QKeySequence(key));
            connect(a, &QAction::triggered, this, invoke);
        };
        action(shell, "New Window", "Ctrl+Shift+N", [this] {
            QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                    {"--workdir", page()->directory()});
        });
        action(shell, "New Tab", "Ctrl+Shift+T", [this] { newTab(); });
        auto group = shell->addMenu("New Tab With Settings");
        connect(group, &QMenu::aboutToShow, this, [this, group] {
            group->clear();
            for (auto p : config.profiles)
                group->addAction(p.name, this,
                                 [this, p] { add(p, p.sameDir ? page()->directory() : QDir::homePath()); });
        });
        shell->addSeparator();
        action(shell, "Preferences…", "Ctrl+,", [this] { preferences(); });
        action(shell, "Close Tab", "Ctrl+Shift+W", [this] { closePage(tabs->currentIndex()); });
        action(shell, "Close Window", "Alt+F4", [this] { close(); });
        action(edit, "Copy", "Ctrl+Shift+C", [this] { page()->copyClipboard(); });
        action(edit, "Paste", "Ctrl+Shift+V", [this] { page()->pasteClipboard(); });
        action(edit, "Find…", "Ctrl+Shift+F", [this] { page()->toggleShowSearchBar(); });
        action(edit, "Clear Screen", "Ctrl+Shift+K", [this] { page()->clear(); });
        action(view, "Bigger", "Ctrl++", [this] { changeFont(1); });
        action(view, "Smaller", "Ctrl+-", [this] { changeFont(-1); });
        action(view, "Default Size", "Ctrl+0", [this] {
            auto p = page()->profile;
            for (auto &saved : config.profiles)
                if (saved.name == p.name)
                    p.size = saved.size;
            page()->apply(p);
            fit(p.columns, p.rows);
        });
        action(view, "Toggle Tab Bar", "Ctrl+Shift+B", [this] {
            config.alwaysTabs = !config.alwaysTabs;
            refreshBar();
        });
        action(window, "Minimize", "", [this] { showMinimized(); });
        action(window, "Zoom", "", [this] { isMaximized() ? showNormal() : showMaximized(); });
        action(window, "Select Next Tab", "Ctrl+PgDown",
               [this] { tabs->setCurrentIndex((tabs->currentIndex() + 1) % tabs->count()); });
        action(window, "Select Previous Tab", "Ctrl+PgUp", [this] {
            tabs->setCurrentIndex((tabs->currentIndex() + tabs->count() - 1) % tabs->count());
        });
        action(help, "Terminal Help", "", [this] {
            QMessageBox::information(this, "Terminal",
                                     "Shell → Preferences edits the default profile.\nUse Ctrl+Shift+T to "
                                     "open a tab.\nCtrl+C still interrupts a running command.");
        });
        auto profile = config.profiles[config.initial];
        QFontMetrics fm(profile.font());
        resize(fm.horizontalAdvance('M') * profile.columns + 24, fm.height() * profile.rows + 8);
        add(profile, dir);
        auto timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this] {
            if (isVisible() && !isMinimized())
                updateCaption();
        });
        timer->start(1000);
    }
    void newTab() {
        if (!page())
            return;
        auto p = config.profiles[config.initial];
        add(p, p.sameDir ? page()->directory() : QDir::homePath());
    }
    void preferences() {
        if (QApplication::activeModalWidget() || !page())
            return;
        Settings dialog(config, this);
        if (dialog.exec() != QDialog::Accepted)
            return;
        config = dialog.value;
        config.transfer(true);
        if (!page())
            return;
        auto p = config.profiles[dialog.selected()];
        page()->apply(p);
        refreshBar();
        fit(p.columns, p.rows);
    }
};

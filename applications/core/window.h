#pragma once
#include <QtWidgets>
#include <QPrintDialog>
#include <QPrinter>

namespace Glacier {
inline QString bin(QString name) {
    return QDir::homePath() + "/.local/bin/" + name;
}
inline void launch(QString mode, QString path = {}) {
    QStringList args{mode};
    if (!path.isEmpty())
        args << path;
    QProcess::startDetached(bin("glacier-core"), args);
}
inline void terminal(QString dir) {
    QProcess::startDetached(bin("glacier-terminal"), {"--workdir", dir});
}
inline QIcon icon(QString name) {
    return QIcon::fromTheme(name);
}
class Window : public QMainWindow {
  public:
    QMenu *file = menuBar()->addMenu("&File");
    QToolBar *bar = nullptr;
    explicit Window(QString name, int w, int h) {
        setWindowTitle(name);
        resize(w, h);
        setAttribute(Qt::WA_DeleteOnClose);
    }
    void toolbar() {
        bar = addToolBar("Toolbar");
        bar->setMovable(false);
        bar->setFloatable(false);
        bar->setIconSize({17, 17});
        bar->setContentsMargins(6, 4, 6, 4);
    }
    QAction *action(QMenu *menu, QString name, QKeySequence key, std::function<void()> f) {
        auto a = menu->addAction(name);
        a->setShortcut(key);
        connect(a, &QAction::triggered, this, f);
        return a;
    }
    QToolButton *tool(QAction *a, QString symbol, QString iconName = {}) {
        auto b = new QToolButton;
        a->setIconText(symbol);
        if (!iconName.isEmpty())
            a->setIcon(icon(iconName));
        b->setDefaultAction(a);
        b->setAccessibleName(a->text().remove('&'));
        b->setFocusPolicy(Qt::StrongFocus);
        b->setProperty("segment", true);
        b->setToolTip(a->text().remove('&') + "  " + a->shortcut().toString());
        if (!iconName.isEmpty() && !icon(iconName).isNull())
            b->setIcon(icon(iconName));
        else {
            b->setText(symbol);
            b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        }
        b->setFixedSize(qMax(31, b->fontMetrics().horizontalAdvance(symbol) + 17), 24);
        bar->addWidget(b);
        return b;
    }
    void stretch() {
        auto spring = new QWidget;
        spring->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        bar->addWidget(spring);
    }
    QLineEdit *search(QString hint) {
        auto field = new QLineEdit;
        field->setProperty("search", true);
        field->setPlaceholderText(hint);
        field->setAccessibleName(hint);
        field->setClearButtonEnabled(true);
        field->setFixedSize(175, 24);
        field->setTextMargins(6, 0, 5, 0);
        field->addAction(icon("edit-find"), QLineEdit::LeadingPosition);
        bar->addWidget(field);
        new QShortcut(QKeySequence::Find, this, [field] {
            field->setFocus();
            field->selectAll();
        });
        return field;
    }
    void finish() {
        file->addSeparator();
        action(file, "Close Window", QKeySequence::Close, [this] { close(); });
        auto window = menuBar()->addMenu("&Window");
        action(window, "Minimize", QKeySequence("Ctrl+M"), [this] { showMinimized(); });
        action(window, "Zoom", {}, [this] { isMaximized() ? showNormal() : showMaximized(); });
        auto help = menuBar()->addMenu("&Help");
        action(help, "About " + qApp->applicationDisplayName(), {}, [this] {
            QMessageBox::about(this, qApp->applicationDisplayName(),
                               "Glacier OS   •   Core Applications\nVersion 1.0");
        });
    }
    void problem(QString text) { QMessageBox::warning(this, qApp->applicationDisplayName(), text); }
};
Window *files(QString);
Window *preferences(QString);
Window *editor(QString);
Window *calculator();
Window *viewer(QString);
} // namespace Glacier

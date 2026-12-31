#include "../../applications/core/finderart.h"
#include "../catalog.h"
#include "../math.h"
#include "../widgets.h"
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <QtConcurrent>
#include <QtWidgets>

namespace {
struct Hit {
    QString name, kind, path;
    KService::Ptr app;
};
QList<Hit> catalog() {
    QList<Hit> list;
    for (auto app : KService::allServices()) {
        const bool setting = app->desktopEntryName().startsWith("kcm_");
        if (setting || (app->isApplication() && !app->noDisplay()))
            list.append({app->name(), setting ? "System Settings" : "Applications", app->entryPath(), app});
    }
    return list;
}
QList<Hit> localFiles() {
    QList<Hit> items;
    QDirIterator it(QDir::homePath(), QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks,
                    QDirIterator::Subdirectories);
    while (it.hasNext() && items.size() < 30000) {
        it.next();
        if (it.filePath().startsWith(QDir::homePath() + "/GlacierOS/build/"))
            continue;
        items.append({it.fileName(), it.fileInfo().isDir() ? "Folders" : "Documents", it.filePath(), {}});
    }
    return items;
}
void preview(QString path) {
    QProcess::startDetached(QDir::homePath() + "/.local/bin/glacier-preview", {path});
}
void openFile(const QString &path) {
    // Do not execute files from search or a stack.
    QFileInfo f(path);
    if (f.isDir()) {
        const auto core = QDir::homePath() + "/.local/bin/glacier-core";
        if (QFileInfo(core).isExecutable())
            QProcess::startDetached(core, {"files", path});
        else
            QProcess::startDetached("/usr/bin/dolphin", {path});
    } else
        preview(path);
}
class Finder final : public QFrame {
    QLineEdit *field = new QLineEdit;
    QListWidget *list = new QListWidget;
    QLabel *hint = new QLabel;
    QList<Hit> apps = catalog(), files, results;
    bool searching = true;
    void refresh() {
        list->clear();
        results.clear();
        const QString text = field->text().trimmed();
        auto add = [this](Hit h) {
            auto icon = h.app ? QIcon::fromTheme(h.app->icon())
                              : QIcon::fromTheme(h.kind == "Calculator" ? "accessories-calculator"
                                                 : h.kind == "Folders"  ? "folder"
                                                                        : "text-x-generic");
            auto item = new QListWidgetItem(icon, h.name, list);
            item->setSizeHint(QSize(370, 26));
            item->setToolTip(h.path.toHtmlEscaped());
            results.append(h);
        };
        if (!text.isEmpty()) {
            if (auto n = Arithmetic::evaluate(text); n && *n != text)
                add({"= " + *n, "Calculator", *n, {}});
            const auto key = text.toCaseFolded();
            for (int pass = 0; pass < 3; ++pass) {
                for (auto source : {&apps, &files}) {
                    for (auto &h : *source) {
                        if (results.size() >= 80)
                            break;
                        const auto name = h.name.toCaseFolded();
                        int rank = name == key ? 0 : name.startsWith(key) ? 1 : name.contains(key) ? 2 : 3;
                        if (rank == pass)
                            add(h);
                    }
                }
            }
        }
        if (list->count())
            list->setCurrentRow(0);
        else
            hint->setText(text.isEmpty() ? "Applications, settings, files and calculations"
                          : searching    ? "Searching local files…"
                                         : "No local matches");
        list->setVisible(list->count() > 0);
        list->setFixedHeight(qMin(12, list->count()) * 26 + 2);
        adjustSize();
    }
    void open(bool look = false) {
        int i = list->currentRow();
        if (i < 0 || i >= results.size())
            return;
        auto h = results[i];
        if (h.app && look)
            return;
        if (h.kind == "Calculator") {
            field->setText(h.path);
            field->selectAll();
            return;
        }
        window()->hide();
        if (h.app)
            (new KIO::ApplicationLauncherJob(h.app))->start();
        else if (look)
            preview(h.path);
        else
            openFile(h.path);
    }
    bool eventFilter(QObject *obj, QEvent *e) override {
        if (e->type() == QEvent::KeyPress) {
            auto k = static_cast<QKeyEvent *>(e);
            if (obj == list && (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter)) {
                open();
                return true;
            }
            if (k->key() == Qt::Key_Up || k->key() == Qt::Key_Down) {
                int dir = k->key() == Qt::Key_Up ? -1 : 1;
                if (list->count())
                    list->setCurrentRow(qBound(0, list->currentRow() + dir, list->count() - 1));
                return true;
            }
            if (k->key() == Qt::Key_Space && (obj == list || k->modifiers() == Qt::ControlModifier)) {
                open(true);
                return true;
            }
        }
        return QFrame::eventFilter(obj, e);
    }

  public:
    Finder(QWidget *overlay, QString query) : QFrame(overlay) {
        setFixedWidth(qMin(452, overlay->width() - 20));
        setObjectName("search");
        setStyleSheet(
            "#search{background:#f4f4f4;border:1px solid "
            "#566478;border-bottom-left-radius:7px;border-bottom-right-radius:7px;}"
            "#band{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #5e95eb,stop:1 #1556ba);}"
            "#brand{font-weight:bold;color:white;font-size:15px;} "
            "QListWidget{background:#fff;border:0px;}");
        auto v = new QVBoxLayout(this);
        v->setSpacing(0);
        v->setContentsMargins(1, 1, 1, 5);
        auto band = new QFrame;
        band->setObjectName("band");
        auto h = new QHBoxLayout(band);
        h->setContentsMargins(12, 6, 8, 6);
        auto label = new QLabel("Search");
        label->setObjectName("brand");
        h->addWidget(label);
        field->setClearButtonEnabled(true);
        field->setAccessibleName("Search local files and applications");
        field->setProperty("search", true);
        field->setTextMargins(6, 0, 5, 0);
        h->addWidget(field);
        v->addWidget(band);
        v->addWidget(list);
        v->addWidget(hint);
        hint->setMargin(6);
        hint->setTextFormat(Qt::PlainText);
        hint->setFixedWidth(width() - 4);
        field->installEventFilter(this);
        list->installEventFilter(this);
        connect(field, &QLineEdit::textChanged, this, [this] { refresh(); });
        connect(field, &QLineEdit::returnPressed, this, [this] { open(); });
        connect(list, &QListWidget::itemClicked, this, [this] { open(); });
        connect(list, &QListWidget::currentRowChanged, this, [this](int i) {
            if (i >= 0 && i < results.size()) {
                auto hit = results[i];
                QString path = hit.app ? QString() : hit.path;
                hint->setText(
                    hint->fontMetrics().elidedText(hit.kind + "   " + path, Qt::ElideMiddle, width() - 22));
            }
        });
        auto watcher = new QFutureWatcher<QList<Hit>>(this);
        connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher] {
            files = watcher->result();
            searching = false;
            refresh();
        });
        watcher->setFuture(QtConcurrent::run(localFiles));
        field->setText(query);
        refresh();
        move(overlay->width() - width() - 10, 24);
        QTimer::singleShot(0, field, [this] { field->setFocus(); });
    }
};
} // namespace
QWidget *createSearch(QWidget *overlay, const QString &query) { return new Finder(overlay, query); }

class StackPanel final : public QWidget {
  public:
    using QWidget::QWidget;
    int arrow = 0;
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath outline;
        outline.addRoundedRect(QRectF(1, 1, width() - 2, height() - 19), 13, 13);
        QPainterPath tip;
        tip.addPolygon(QPolygonF{{qreal(arrow - 17), height() - 19.},
                                 {qreal(arrow), height() - 2.},
                                 {qreal(arrow + 17), height() - 19.}});
        p.setBrush(QColor(24, 21, 31, 220));
        p.setPen(QPen(QColor(210, 205, 216, 136), 1.2));
        p.drawPath(outline.united(tip));
    }
};

QWidget *createStack(QWidget *overlay, QString name) {
    const bool apps = name == "apps", docs = name == "documents";
    auto panel = new StackPanel(overlay);
    auto box = new QVBoxLayout(panel);
    box->setContentsMargins(17, 8, 17, 30);
    auto title = new QLabel(apps ? "Applications" : docs ? "Documents" : "Downloads");
    title->setStyleSheet("color:#dfdae4;font:bold 13px 'Noto Sans';background:transparent");
    title->setAlignment(Qt::AlignCenter);
    box->addWidget(title);
    const auto path = apps ? QString("finder:Applications")
                           : QStandardPaths::writableLocation(docs ? QStandardPaths::DocumentsLocation
                                                                   : QStandardPaths::DownloadLocation);
    auto grid = new QListWidget;
    grid->setStyleSheet("QListWidget{font-size:12px;color:white;background:transparent;border:none;} "
                        "QListWidget::item:selected{background:rgba(155,166,192,94);border-radius:9px;}");
    grid->setAccessibleName(title->text());
    grid->setViewMode(QListView::IconMode);
    grid->setMovement(QListView::Static);
    grid->setIconSize({92, 92});
    grid->setGridSize({128, 126});
    grid->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    grid->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    box->addWidget(grid);
    auto catalog = Glacier::Catalog::entries();
    if (apps) {
        for (auto &app : catalog)
            new QListWidgetItem(app.icon(), app.name, grid);
    } else {
        Glacier::Finder::FileIcons provider;
        for (auto &file : QDir(path).entryInfoList(
                 QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks, QDir::Time)) {
            auto item = new QListWidgetItem(provider.icon(file), file.fileName(), grid);
            item->setData(Qt::UserRole, file.filePath());
            if (grid->count() == 60)
                break;
        }
    }
    QPixmap arrow(92, 92);
    arrow.fill(Qt::transparent);
    {
        QPainter p(&arrow);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(Qt::white, 3));
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawEllipse(19, 19, 54, 54);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        QPainterPath a;
        a.moveTo(34, 59);
        a.quadTo(29, 38, 48, 36);
        a.lineTo(48, 28);
        a.lineTo(62, 41);
        a.lineTo(48, 54);
        a.lineTo(48, 46);
        a.quadTo(36, 46, 34, 59);
        p.drawPath(a);
    }
    auto reveal = new QListWidgetItem(QIcon(arrow), "Open in Finder", grid);
    auto choose = [=](QListWidgetItem *item) {
        if (!overlay->isVisible() || !item)
            return;
        overlay->hide();
        if (item == reveal)
            QProcess::startDetached(QDir::homePath() + "/.local/bin/glacier-core", {"files", path});
        else if (apps)
            Glacier::Catalog::launch(catalog.at(grid->row(item)));
        else
            openFile(item->data(Qt::UserRole).toString());
    };
    QObject::connect(grid, &QListWidget::itemClicked, overlay, choose);
    QObject::connect(grid, &QListWidget::itemActivated, overlay, choose);
    int columns = qBound(1, qMin(grid->count(), (overlay->width() - 85) / 128), 6);
    int rows = (grid->count() + columns - 1) / columns;
    panel->resize(columns * 128 + 54, qMin(overlay->height() - 145, 67 + rows * 126));
    int anchor = overlay->width() / 2 +
                 qMin(66, (overlay->width() - 104) / 17) * (apps   ? 5
                                                            : docs ? 6
                                                                   : 7) +
                 16;
    int left = qBound(8, anchor - panel->width() / 2, overlay->width() - panel->width() - 8);
    panel->arrow = qBound(22, anchor - left, panel->width() - 22);
    panel->move(left, overlay->height() - panel->height() - 83);
    grid->setFocus();
    return panel;
}

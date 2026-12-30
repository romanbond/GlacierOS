#include "window.h"
#include <KIO/CopyJob>
#include <KIO/Paste>
#include <KIO/PasteJob>
#include <KIO/OpenUrlJob>
#include <KJob>
#include <QPdfDocument>

namespace Glacier {
namespace {
class Filter final : public QSortFilterProxyModel {
  public:
    QString folder, query;
    void updateQuery(QString dir, QString text) {
        folder = dir;
        query = text;
        invalidateFilter();
    }
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override {
        auto fs = static_cast<QFileSystemModel *>(sourceModel());
        return query.isEmpty() || fs->filePath(parent) != folder ||
               fs->fileName(fs->index(row, 0, parent)).contains(query, Qt::CaseInsensitive);
    }
};

// Only load the visible covers. Decode a small copy of each image.
class Covers final : public QWidget {
    QCache<QString, QPixmap> cache{20};
    QPixmap cover(QFileInfo f) {
        auto key = f.filePath() + QString::number(f.lastModified().toMSecsSinceEpoch());
        if (auto hit = cache.object(key))
            return *hit;
        QPixmap pix;
        if (f.isFile() && f.size() < 64 * 1024 * 1024) {
            QImageReader image(f.filePath());
            auto size = image.size();
            if (size.isValid() && qint64(size.width()) * size.height() < 50000000) {
                image.setScaledSize(size.scaled(360, 300, Qt::KeepAspectRatio));
                image.setAutoTransform(true);
                pix = QPixmap::fromImage(image.read());
            } else if (f.suffix().toLower() == "pdf") {
                QPdfDocument pdf;
                if (pdf.load(f.filePath()) == QPdfDocument::Error::None && pdf.pageCount()) {
                    auto size = pdf.pagePointSize(0).toSize().scaled(360, 300, Qt::KeepAspectRatio);
                    pix = QPixmap(size);
                    pix.fill(Qt::white);
                    QPainter painter(&pix);
                    painter.drawImage(0, 0, pdf.render(0, size));
                }
            } else if (QMimeDatabase().mimeTypeForFile(f).name().startsWith("text/")) {
                QFile text(f.filePath());
                if (text.open(QIODevice::ReadOnly)) {
                    pix = QPixmap(232, 300);
                    pix.fill(Qt::white);
                    QPainter painter(&pix);
                    painter.setPen(QColor("#282830"));
                    painter.setFont(QFont("Noto Sans", 9));
                    painter.drawText(pix.rect().adjusted(15, 20, -15, -20), Qt::TextWrapAnywhere,
                                     QString::fromUtf8(text.read(2048)));
                }
            }
        }
        if (pix.isNull())
            pix = QFileIconProvider().icon(f).pixmap(192, 192);
        cache.insert(key, new QPixmap(pix));
        return pix;
    }

  public:
    QTreeView *list;
    std::function<void(int)> step;
    explicit Covers(QTreeView *view) : list(view) { setMinimumHeight(160); }
    void mousePressEvent(QMouseEvent *e) override { step(e->pos().x() < width() / 2 ? -1 : 1); }
    void wheelEvent(QWheelEvent *e) override { step(e->angleDelta().y() > 0 ? -1 : 1); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor(15, 16, 19));
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        auto root = list->rootIndex();
        int n = list->model()->rowCount(root);
        int current = qMax(0, list->currentIndex().row());
        int h = qMin(height() - 57, width() / 3);
        for (int d : {-3, 3, -2, 2, -1, 1, 0}) {
            if (current + d < 0 || current + d >= n)
                continue;
            auto i = list->model()->index(current + d, 0, root);
            auto pix = cover(QFileInfo(i.data(QFileSystemModel::FilePathRole).toString()));
            if (pix.isNull())
                continue;
            auto size = pix.size().scaled(h, h, Qt::KeepAspectRatio);
            int x = width() / 2 + (d == 0 ? 0 : (d < 0 ? -1 : 1) * (h * 0.53 + abs(d) * h * .36));
            if (d) {
                size.setWidth(size.width() * .55);
                size.setHeight(size.height() * .78);
            }
            int y = (height() - 35 + size.height()) / 2;
            QRect dest(x - size.width() / 2, y - size.height(), size.width(), size.height());
            if (d) {
                // Taper the edge facing the selected cover.
                QPolygonF source(QRectF(0, 0, pix.width(), pix.height()));
                source.removeLast();
                QPolygonF target{dest.topLeft(), dest.topRight(), dest.bottomRight(), dest.bottomLeft()};
                int near = d < 0 ? 1 : 0;
                target[near].ry() += dest.height() * .13;
                target[3 - near].ry() -= dest.height() * .13;
                QTransform projection;
                if (QTransform::quadToQuad(source, target, projection)) {
                    auto bounds = projection.mapRect(QRectF(pix.rect())).toAlignedRect();
                    pix = pix.transformed(projection, Qt::SmoothTransformation);
                    dest = bounds;
                }
            }
            p.setOpacity(d ? .82 : 1);
            p.drawPixmap(dest, pix);
            p.save();
            p.setClipRect(0, y, width(), height() - y - 28);
            p.translate(0, y * 2 + 2);
            p.scale(1, -1);
            p.setOpacity(.23);
            p.drawPixmap(dest, pix);
            p.restore();
            if (!d) {
                p.setPen(Qt::white);
                p.drawText(0, height() - 29, width(), 25, Qt::AlignCenter,
                           p.fontMetrics().elidedText(i.data().toString(), Qt::ElideMiddle, width() - 20));
            }
        }
    }
};

class Files final : public Window {
    class GlacierIcons final : public QFileIconProvider {
      public:
        QIcon icon(const QFileInfo &f) const override {
            if (f.isDir() && !f.isSymLink())
                return QIcon::fromTheme("folder");
            return QFileIconProvider::icon(f);
        }
    };
    QFileSystemModel *fs = new QFileSystemModel(this);
    Filter *model = new Filter;
    QListWidget *places = new QListWidget;
    QListView *icons = new QListView;
    QTreeView *list = new QTreeView;
    QColumnView *columns = new QColumnView;
    QStackedWidget *pages = new QStackedWidget;
    Covers *covers = new Covers(list);
    QSplitter *detail = new QSplitter(Qt::Vertical);
    QLabel *info = new QLabel;
    QLineEdit *field;
    QAction *back, *forward;
    QString dir;
    QStringList history;
    int pos = -1;
    QAbstractItemView *view = nullptr;
    QString path(QModelIndex i) const { return fs->filePath(model->mapToSource(i)); }
    QString selected() const { return path(view->currentIndex()); }
    QList<QUrl> selection() const {
        QList<QUrl> urls;
        for (auto i : view->selectionModel()->selectedIndexes())
            if (i.column() == 0)
                urls << QUrl::fromLocalFile(path(i));
        return urls;
    }
    void updateStatus() {
        if (!view)
            return;
        int n = model->rowCount(view->rootIndex());
        auto bytes = QStorageInfo(dir).bytesAvailable();
        info->setText(QString("%1 item%2    •    %3 available")
                          .arg(n)
                          .arg(n == 1 ? "" : "s", QLocale().formattedDataSize(bytes)));
        covers->update();
    }
    void travel(int distance) {
        int target = pos + distance;
        if (target < 0 || target >= history.size())
            return;
        if (!QFileInfo(history[target]).isDir()) {
            problem("This folder no longer exists.");
            return;
        }
        pos = target;
        go(history[pos], false);
    }
    void go(QString target, bool record = true) {
        QFileInfo f(target);
        if (!f.isDir() || !f.isReadable()) {
            problem("Cannot open this folder.");
            return;
        }
        dir = QDir::cleanPath(f.absoluteFilePath());
        if (record && history.value(pos) != dir) {
            history = history.mid(0, pos + 1);
            history << dir;
            pos = history.size() - 1;
        }
        back->setEnabled(pos > 0);
        forward->setEnabled(pos + 1 < history.size());
        field->clear();
        model->updateQuery(dir, {});
        auto root = model->mapFromSource(fs->setRootPath(dir));
        for (auto v : QList<QAbstractItemView *>{icons, list, columns}) {
            v->setCurrentIndex({});
            v->setRootIndex(root);
        }
        setWindowTitle(f.fileName().isEmpty() ? "Glacier HD" : f.fileName());
        places->setCurrentRow(-1);
        for (int i = 0; i < places->count(); i++)
            if (places->item(i)->data(Qt::UserRole).toString() == dir)
                places->setCurrentRow(i);
        updateStatus();
    }
    void open(QString name) {
        if (name.isEmpty())
            return;
        QFileInfo f(name);
        if (f.isDir()) {
            go(name);
            return;
        }
        if (!f.isFile())
            return;
        auto mime = QMimeDatabase().mimeTypeForFile(f).name();
        const auto suite = bin("glacier-suite");
        const QMap<QString, QString> handlers = {{"text/calendar", "calendar"}, {"text/vcard", "contacts"},
                                                {"text/x-vcard", "contacts"}, {"text/html", "browser"},
                                                {"message/rfc822", "mail"}};
        if (QFileInfo(suite).isExecutable() && handlers.contains(mime))
            QProcess::startDetached(suite, {handlers.value(mime), name});
        else if (mime == "application/pdf" || QImageReader(name).canRead())
            launch("viewer", name);
        else if (mime.startsWith("text/") || mime == "application/json")
            launch("editor", name);
        else {
            auto job = new KIO::OpenUrlJob(QUrl::fromLocalFile(name));
            job->setRunExecutables(false);
            job->start();
        }
    }
    void look() {
        if (!selected().isEmpty())
            QProcess::startDetached(bin("glacier-preview"), {selected()});
    }
    void changeName(bool create) {
        auto old = selected();
        if (!create && old.isEmpty())
            return;
        bool ok;
        auto name = QInputDialog::getText(this, create ? "New Folder" : "Rename", "Name", QLineEdit::Normal,
                                          create ? "untitled folder" : QFileInfo(old).fileName(), &ok);
        if (!ok || name.isEmpty())
            return;
        if (name.contains('/') || name == "." || name == "..") {
            problem("Choose a valid name.");
            return;
        }
        auto parent = create ? QDir(dir) : QFileInfo(old).dir();
        if (!(create ? parent.mkdir(name) : parent.rename(old, name)))
            problem("The name is in use or the folder is read-only.");
    }
    void copy(bool cut) {
        auto urls = selection();
        if (urls.isEmpty())
            return;
        auto mime = new QMimeData;
        mime->setUrls(urls);
        KIO::setClipboardDataCut(mime, cut);
        qApp->clipboard()->setMimeData(mime);
    }
    void monitor(KJob *job) {
        connect(job, &KJob::result, this, [this](KJob *job) {
            if (job->error())
                problem(job->errorString());
        });
    }
    void mode(int m) {
        auto index = view ? view->currentIndex() : QModelIndex();
        covers->setVisible(m == 3);
        pages->setCurrentIndex(m == 3 ? 1 : m);
        view = m == 0   ? static_cast<QAbstractItemView *>(icons)
               : m == 2 ? static_cast<QAbstractItemView *>(columns)
                        : list;
        if (index.isValid() && index.parent() == view->rootIndex())
            view->setCurrentIndex(index.siblingAtColumn(0));
        if (m == 3) {
            detail->setSizes({255, 210});
            if (!list->currentIndex().isValid())
                list->setCurrentIndex(model->index(0, 0, list->rootIndex()));
        }
        view->setFocus();
        updateStatus();
    }
    bool eventFilter(QObject *object, QEvent *e) override {
        if (object == view && e->type() == QEvent::KeyPress) {
            auto k = static_cast<QKeyEvent *>(e);
            if (covers->isVisible() && (k->key() == Qt::Key_Left || k->key() == Qt::Key_Right)) {
                covers->step(k->key() == Qt::Key_Left ? -1 : 1);
                return true;
            }
            if (k->key() == Qt::Key_Space && !k->modifiers()) {
                if (!k->isAutoRepeat())
                    look();
                return true;
            }
            if (k->key() == Qt::Key_Return && !k->modifiers()) {
                open(selected());
                return true;
            }
        }
        return Window::eventFilter(object, e);
    }

  public:
    explicit Files(QString initial) : Window("Files", 844, 521) {
        toolbar();
        setMinimumSize(660, 380);
        auto edit = menuBar()->addMenu("&Edit"), views = menuBar()->addMenu("&View"),
             nav = menuBar()->addMenu("&Go");
        action(file, "New Window", QKeySequence::New, [this] { launch("files", dir); });
        auto folder =
            action(file, "New Folder", QKeySequence("Ctrl+Shift+N"), [this] { changeName(true); });
        auto openAction = action(file, "Open", QKeySequence::Open, [this] { open(selected()); });
        auto rename = action(file, "Rename", QKeySequence("F2"), [this] { changeName(false); });
        auto quick = action(file, "Quick Look", {}, [this] { look(); });
        auto trash = action(file, "Move to Trash", QKeySequence::Delete, [this] {
            auto urls = selection();
            if (urls.isEmpty())
                return;
            if (QMessageBox::question(
                    this, "Move to Trash", QString("Move %1 item(s) to the Trash?").arg(urls.size()),
                    QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes)
                monitor(KIO::trash(urls));
        });
        auto cut = action(edit, "Cut", QKeySequence::Cut, [this] { copy(true); });
        auto copyAction = action(edit, "Copy", QKeySequence::Copy, [this] { copy(false); });
        auto paste = action(edit, "Paste", QKeySequence::Paste, [this] {
            auto data = qApp->clipboard()->mimeData();
            if (data && data->hasUrls())
                monitor(KIO::paste(data, QUrl::fromLocalFile(dir)));
        });
        action(edit, "Select All", QKeySequence::SelectAll, [this] { view->selectAll(); });
        back = action(nav, "Back", QKeySequence("Alt+Left"), [this] { travel(-1); });
        forward = action(nav, "Forward", QKeySequence("Alt+Right"), [this] { travel(1); });
        tool(back, "◀");
        tool(forward, "▶");
        bar->addSeparator();
        action(nav, "Enclosing Folder", QKeySequence("Alt+Up"),
               [this] { go(QFileInfo(dir).absolutePath()); });
        action(nav, "Home", QKeySequence("Alt+Home"), [this] { go(QDir::homePath()); });
        action(nav, "Go to Folder…", QKeySequence("Ctrl+L"), [this] {
            auto path = QInputDialog::getText(this, "Go to Folder", "Location", QLineEdit::Normal, dir);
            if (path.startsWith("~/"))
                path.replace(0, 1, QDir::homePath());
            if (!path.isEmpty())
                go(QDir(dir).absoluteFilePath(path));
        });
        auto shell = action(nav, "Open in Terminal", QKeySequence("F4"), [this] { terminal(dir); });
        action(nav, "Open in Dolphin", {}, [this] { QProcess::startDetached("/usr/bin/dolphin", {dir}); });
        auto group = new QActionGroup(this);
        QStringList labels{"Icons", "List", "Columns", "Cover Flow"}, symbols{"▦", "☷", "▥", "◧"};
        for (int i = 0; i < 4; i++) {
            auto a = action(views, labels[i], QKeySequence("Ctrl+" + QString::number(i + 1)),
                            [this, i] { mode(i); });
            a->setCheckable(true);
            group->addAction(a);
            tool(a, symbols[i]);
        }
        auto hidden = action(views, "Show Hidden Files", QKeySequence("Ctrl+H"),
                             [this] { fs->setFilter(fs->filter() ^ QDir::Hidden); });
        hidden->setCheckable(true);
        bar->addSeparator();
        tool(quick, "◉", "document-preview");
        auto actions = new QMenu(this);
        actions->addActions({folder, rename, trash, shell});
        auto settings = tool(actions->menuAction(), "⚙");
        settings->setMenu(actions);
        settings->setPopupMode(QToolButton::InstantPopup);
        settings->setToolTip("Actions");
        stretch();
        field = search("Search");
        connect(field, &QLineEdit::textChanged, this, [this](QString t) {
            model->updateQuery(dir, t);
            updateStatus();
        });
        auto splitter = new QSplitter;
        setCentralWidget(splitter);
        splitter->setHandleWidth(1);
        splitter->addWidget(places);
        splitter->addWidget(pages);
        splitter->setStretchFactor(1, 1);
        places->setStyleSheet("QListWidget{background:#dce5ed;border:0;border-right:1px solid #9ea7ae;} "
                              "QListWidget::item{padding-left:8px;} "
                              "QListWidget::item:selected{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
                              "stop:0 #82a1c7,stop:1 #436eaa);color:white;}");
        places->setIconSize({18, 18});
        splitter->setSizes({163, 681});
        auto place = [this](QString text, QString image = {}, QString path = {}) {
            auto item = new QListWidgetItem(path.isEmpty() ? QString("  ") + text : text, places);
            item->setSizeHint({145, 24});
            if (path.isEmpty()) {
                item->setFlags(Qt::NoItemFlags);
                auto f = font();
                f.setBold(true);
                f.setPixelSize(11);
                item->setFont(f);
                item->setForeground(QColor("#596874"));
            } else {
                item->setIcon(icon(image).isNull() ? icon("folder") : icon(image));
                item->setData(Qt::UserRole, path);
            }
        };
        place("DEVICES");
        place("Glacier HD", "drive-harddisk", "/");
        for (auto volume : QStorageInfo::mountedVolumes())
            if (volume.rootPath().startsWith("/media/"))
                place(volume.displayName(), "drive-removable-media", volume.rootPath());
        place("PLACES");
        auto home = QDir::homePath();
        place("Desktop", "user-desktop", home + "/Desktop");
        place(QFileInfo(home).fileName(), "user-home", home);
        place("Applications", "applications-other", "apps:");
        for (auto name : QStringList{"Documents", "Downloads", "Pictures", "Music", "Movies"})
            if (QFileInfo(home + "/" + name).isDir())
                place(name, "folder-" + name.toLower(), home + "/" + name);
        place("SHARED");
        place("Network", "network-workgroup", "remote:/");
        place("Trash", "user-trash", "trash:/");
        connect(places, &QListWidget::itemClicked, this, [this](auto item) {
            auto p = item->data(Qt::UserRole).toString();
            if (p == "apps:")
                QProcess::startDetached("/usr/bin/dolphin", {"applications:/"});
            else if (p.endsWith(":/"))
                QProcess::startDetached("/usr/bin/dolphin", {p});
            else if (!p.isEmpty())
                go(p);
        });
        static GlacierIcons provider;
        fs->setIconProvider(&provider);
        fs->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
        model->setParent(this);
        model->setSourceModel(fs);
        model->setSortCaseSensitivity(Qt::CaseInsensitive);
        pages->addWidget(icons);
        pages->addWidget(detail);
        pages->addWidget(columns);
        detail->addWidget(covers);
        detail->addWidget(list);
        detail->setHandleWidth(2);
        for (auto v : QList<QAbstractItemView *>{icons, list, columns}) {
            v->setModel(model);
            v->installEventFilter(this);
            v->setFrameShape(QFrame::NoFrame);
            v->setEditTriggers(QAbstractItemView::NoEditTriggers);
            v->setSelectionMode(QAbstractItemView::ExtendedSelection);
            v->setDragEnabled(true);
            v->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(v, &QWidget::customContextMenuRequested, this, [=](QPoint point) {
                QMenu menu;
                menu.addActions({openAction, quick, folder, rename, cut, copyAction, paste, trash, shell});
                menu.exec(v->viewport()->mapToGlobal(point));
            });
            connect(v, &QAbstractItemView::doubleClicked, this, [this](QModelIndex i) { open(path(i)); });
        }
        icons->setViewMode(QListView::IconMode);
        icons->setMovement(QListView::Static);
        icons->setResizeMode(QListView::Adjust);
        icons->setWordWrap(true);
        icons->setSpacing(6);
        icons->setGridSize({113, 102});
        icons->setIconSize({65, 65});
        list->setRootIsDecorated(false);
        list->setItemsExpandable(false);
        list->setAlternatingRowColors(true);
        list->setSortingEnabled(true);
        list->sortByColumn(0, Qt::AscendingOrder);
        list->setColumnWidth(0, 260);
        list->setSelectionBehavior(QAbstractItemView::SelectRows);
        connect(list->selectionModel(), &QItemSelectionModel::currentChanged, covers,
                [this] { covers->update(); });
        covers->step = [this](int d) {
            int n = model->rowCount(list->rootIndex());
            if (n)
                list->setCurrentIndex(
                    model->index(qBound(0, list->currentIndex().row() + d, n - 1), 0, list->rootIndex()));
        };
        connect(fs, &QFileSystemModel::directoryLoaded, this, [this] { updateStatus(); });
        connect(model, &QAbstractItemModel::rowsInserted, this, [this] { updateStatus(); });
        connect(model, &QAbstractItemModel::rowsRemoved, this, [this] { updateStatus(); });
        info->setAlignment(Qt::AlignCenter);
        statusBar()->addWidget(info, 1);
        auto size = new QSlider(Qt::Horizontal);
        size->setRange(32, 128);
        size->setValue(65);
        size->setFixedWidth(95);
        connect(size, &QSlider::valueChanged, this, [this](int n) {
            icons->setIconSize({n, n});
            icons->setGridSize({qMax(95, n + 46), n + 40});
        });
        statusBar()->addPermanentWidget(size);
        finish();
        group->actions().first()->trigger();
        go(QFileInfo(initial).isDir() ? initial : home);
    }
};
} // namespace
Window *files(QString path) {
    return new Files(path);
}
} // namespace Glacier

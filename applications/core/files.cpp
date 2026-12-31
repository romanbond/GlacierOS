#include "../../desktop/catalog.h"
#include "finderart.h"
#include "window.h"
#include <KIO/CopyJob>
#include <KIO/OpenUrlJob>
#include <KIO/Paste>
#include <KIO/PasteJob>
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
    QVariant headerData(int column, Qt::Orientation orientation, int role) const override {
        if (orientation == Qt::Horizontal && role == Qt::DisplayRole && column >= 0 && column < 4)
            return QStringList{"Name", "Size", "Kind", "Date Modified"}[column];
        return QSortFilterProxyModel::headerData(column, orientation, role);
    }
    QVariant data(const QModelIndex &i, int role) const override {
        if (role == Qt::DisplayRole && i.column() == 3 && qobject_cast<QFileSystemModel *>(sourceModel())) {
            auto date = static_cast<QFileSystemModel *>(sourceModel())->lastModified(mapToSource(i));
            return date.toString("MMM d, yyyy h:mm AP");
        }
        return QSortFilterProxyModel::data(i, role);
    }
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override {
        if (left.column() == 0) {
            static const QCollator collator = [] {
                QCollator c(QLocale::English);
                c.setCaseSensitivity(Qt::CaseInsensitive);
                c.setNumericMode(true);
                return c;
            }();
            return collator.compare(left.data().toString(), right.data().toString()) < 0;
        }
        if (auto fs = qobject_cast<QFileSystemModel *>(sourceModel())) {
            if (left.column() == 1)
                return fs->size(left) < fs->size(right);
            if (left.column() == 3)
                return fs->lastModified(left) < fs->lastModified(right);
        }
        return QSortFilterProxyModel::lessThan(left, right);
    }
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override {
        auto fs = qobject_cast<QFileSystemModel *>(sourceModel());
        if (!fs)
            return sourceModel()
                ->index(row, 0, parent)
                .data()
                .toString()
                .contains(query, Qt::CaseInsensitive);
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
            pix = Finder::FileIcons().icon(f).pixmap(300, 300);
        cache.insert(key, new QPixmap(pix));
        return pix;
    }

    QVariantAnimation movement;
    qreal position = 0;
    QVector<QPair<QPolygonF, int>> hit;
    bool dragging = false;
    QRectF track() const { return QRectF(width() * .125, height() - 32, width() * .75, 15); }
    int count() const { return list->model()->rowCount(list->rootIndex()); }
    int current() const { return qMax(0, list->currentIndex().row()); }
    void scrub(qreal x) {
        auto r = track().adjusted(20, 0, -20, 0);
        int row = qRound(qBound(0., (x - r.left()) / r.width(), 1.) * (count() - 1));
        step(row - current());
    }

  public:
    QTreeView *list;
    std::function<void(int)> step;
    std::function<void()> open;
    explicit Covers(QTreeView *view) : list(view) {
        setMinimumHeight(170);
        setAccessibleName("Cover Flow");
        movement.setDuration(215);
        movement.setEasingCurve(QEasingCurve::OutCubic);
        connect(&movement, &QVariantAnimation::valueChanged, this, [this](QVariant v) {
            position = v.toReal();
            update();
        });
    }
    void sync() {
        movement.stop();
        if (!isVisible() || dragging || qAbs(position - current()) > 5)
            position = current();
        else {
            movement.setStartValue(position);
            movement.setEndValue(qreal(current()));
            movement.start();
        }
        update();
    }
    void mousePressEvent(QMouseEvent *e) override {
        list->setFocus();
        if (!count())
            return;
        if (track().adjusted(-1, -4, 1, 4).contains(e->position())) {
            if (e->position().x() < track().left() + 17)
                step(-1);
            else if (e->position().x() > track().right() - 17)
                step(1);
            else {
                dragging = true;
                scrub(e->position().x());
            }
            return;
        }
        for (auto it = hit.crbegin(); it != hit.crend(); ++it)
            if (it->first.containsPoint(e->position(), Qt::OddEvenFill)) {
                step(it->second - current());
                return;
            }
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (dragging)
            scrub(e->position().x());
    }
    void mouseReleaseEvent(QMouseEvent *) override { dragging = false; }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        for (auto &entry : hit)
            if (entry.second == current() && entry.first.containsPoint(e->position(), Qt::OddEvenFill)) {
                open();
                break;
            }
    }
    void wheelEvent(QWheelEvent *e) override {
        auto delta = e->angleDelta();
        int direction = qAbs(delta.x()) > qAbs(delta.y()) ? delta.x() : delta.y();
        if (direction)
            step(direction > 0 ? -1 : 1);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), Qt::black);
        hit.clear();
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        int n = count();
        if (!n) {
            p.setPen(QColor("#bdbdbd"));
            p.drawText(rect(), Qt::AlignCenter, "No items");
            return;
        }
        qreal center = width() * .5, span = qMin(width() * .30, height() * .74);
        qreal floor = height() * .76;
        qreal focus = qBound(0., position, qreal(n - 1));
        QList<int> rows;
        for (int i = qMax(0, qRound(focus) - 7); i <= qMin(n - 1, qRound(focus) + 7); ++i)
            rows << i;
        std::sort(rows.begin(), rows.end(),
                  [focus](int a, int b) { return qAbs(a - focus) > qAbs(b - focus); });
        for (int row : rows) {
            auto idx = list->model()->index(row, 0, list->rootIndex());
            auto path = idx.data(QFileSystemModel::FilePathRole).toString();
            QPixmap pix = path.isEmpty() ? idx.data(Qt::DecorationRole).value<QIcon>().pixmap(300)
                                         : cover(QFileInfo(path));
            if (pix.isNull())
                continue;
            qreal d = row - focus, dist = qAbs(d), tilt = qMin(1., dist);
            auto size = QSizeF(pix.size()).scaled(span, height() * .63, Qt::KeepAspectRatio);
            qreal w = size.width() * (1 - .44 * tilt), h = size.height() * (1 - .08 * tilt);
            qreal offset = tilt * (span * .50 + w * .46) + qMax(0., dist - 1) * span * .15;
            qreal x = center + (d < 0 ? -offset : offset);
            qreal y = floor - h, skew = h * .13 * tilt * (d < 0 ? 1 : -1);
            QPolygonF quad{{x - w / 2, y - skew},
                           {x + w / 2, y + skew},
                           {x + w / 2, floor - skew * .36},
                           {x - w / 2, floor + skew * .36}};
            hit.append({quad, row});
            QPolygonF src{{0, 0},
                          {qreal(pix.width()), 0},
                          {qreal(pix.width()), qreal(pix.height())},
                          {0, qreal(pix.height())}};
            for (bool reflect : {true, false}) {
                QPolygonF target = quad;
                if (reflect)
                    for (int k = 0; k < 2; k++)
                        target[k].setY(2 * quad[3 - k].y() - quad[k].y());
                QTransform matrix;
                if (!QTransform::quadToQuad(src, target, matrix))
                    continue;
                p.save();
                p.setPen(Qt::NoPen);
                p.setBrush(Qt::black);
                p.drawPolygon(target);
                p.setOpacity(qMax(.23, 1 - .14 * tilt - .093 * dist) * (reflect ? .37 : 1.));
                p.setTransform(matrix);
                p.drawPixmap(0, 0, pix);
                p.restore();
            }
        }
        QLinearGradient fade(0, floor, 0, height());
        fade.setColorAt(0, QColor(0, 0, 0, 0));
        fade.setColorAt(1, Qt::black);
        p.fillRect(QRectF(0, floor, width(), height() - floor), fade);
        auto idx = list->model()->index(current(), 0, list->rootIndex());
        p.setPen(Qt::white);
        auto f = font();
        f.setPixelSize(12);
        p.setFont(f);
        p.drawText(0, qMin(int(floor + 6), height() - 55), width(), 21, Qt::AlignCenter,
                   p.fontMetrics().elidedText(idx.data().toString(), Qt::ElideMiddle, width() - 24));
        auto r = track();
        QLinearGradient rail(r.topLeft(), r.bottomLeft());
        rail.setColorAt(0, "#555");
        rail.setColorAt(.54, "#141414");
        rail.setColorAt(1, "#050505");
        p.setPen(QPen(QColor("#a0a0a0"), 1));
        p.setBrush(rail);
        p.drawRoundedRect(r, 7, 7);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#bdbdbd"));
        for (int sign : {-1, 1}) {
            p.save();
            p.translate(center + sign * (r.width() / 2 - 10), r.center().y());
            p.scale(sign, 1);
            p.drawPolygon(QPolygonF{{-3, -4}, {3, 0}, {-3, 4}});
            p.restore();
        }
        r.adjust(19, 0, -19, 0);
        p.setBrush(QColor("#55565a"));
        p.drawRoundedRect(r, 6, 6);
        qreal handle = r.width() * qBound(.075, 6. / n, 1.);
        qreal x = r.left() + (r.width() - handle) * focus / qMax(1, n - 1);
        p.setBrush(rail);
        p.setPen(QColor("#b4b4b4"));
        p.drawRoundedRect(QRectF(x, r.top(), handle, r.height()), 7, 7);
        for (int offset : {-9, -7, -5})
            p.drawLine(width() / 2 - 7, height() + offset, width() / 2 + 7, height() + offset);
    }
};

class Files final : public Window {
    QStandardItemModel *collection = new QStandardItemModel(this);
    QTimer scan;
    std::unique_ptr<QDirIterator> iterator;
    QList<QAction *> localActions;
    QList<Catalog::Entry> apps;
    QSlider *zoom = new QSlider(Qt::Horizontal);
    int normalZoom = 128;
    bool virtualFolder() const { return dir.startsWith("finder:"); }
    void populate() {
        collection->clear();
        collection->setColumnCount(4);
        auto name = dir.mid(7);
        if (name == "Applications" || name == "Utilities") {
            apps = Catalog::entries(name == "Utilities");
            for (int index = 0; index < apps.size(); ++index) {
                auto &app = apps[index];
                auto item = new QStandardItem(app.icon(), app.name);
                item->setData(index, Qt::UserRole + 3);
                collection->appendRow({item, new QStandardItem("—"),
                                       new QStandardItem(app.id.isEmpty() ? "Folder" : "Application"),
                                       new QStandardItem("—")});
            }
        } else {
            iterator = std::make_unique<QDirIterator>(QDir::homePath(), QDir::Files | QDir::NoSymLinks,
                                                      QDirIterator::Subdirectories);
            scan.start(10);
        }
    }
    void scanBatch() {
        auto filter = dir.mid(7);
        auto today = QDate::currentDate();
        static Finder::FileIcons provider;
        for (int n = 0; n < 80 && iterator && iterator->hasNext(); ++n) {
            QFileInfo f(iterator->next());
            auto age = f.lastModified().date().daysTo(today);
            if (filter.startsWith("All ")) {
                auto mime = QMimeDatabase().mimeTypeForFile(f, QMimeDatabase::MatchExtension).name();
                if (!(filter == "All Images"   ? mime.startsWith("image/")
                      : filter == "All Movies" ? mime.startsWith("video/")
                                               : mime.startsWith("text/") || mime == "application/pdf" ||
                                                     mime.contains("document")))
                    continue;
            } else if (!(filter == "Today"       ? age == 0
                         : filter == "Yesterday" ? age == 1
                                                 : age >= 0 && age < 7))
                continue;
            auto item = new QStandardItem(provider.icon(f), f.fileName());
            item->setData(f.filePath(), QFileSystemModel::FilePathRole);
            item->setToolTip(f.filePath());
            collection->appendRow({item, new QStandardItem(QLocale().formattedDataSize(f.size())),
                                   new QStandardItem(f.suffix().toUpper()),
                                   new QStandardItem(f.lastModified().toString("MMM d, yyyy h:mm AP"))});
        }
        if (!iterator || !iterator->hasNext()) {
            scan.stop();
            iterator.reset();
            updateStatus();
        }
    }
    void activate(QModelIndex i) {
        auto index = i.siblingAtColumn(0);
        auto app = index.data(Qt::UserRole + 3);
        if (virtualFolder() && app.isValid() && app.toInt() >= 0 && app.toInt() < apps.size()) {
            const auto entry = apps[app.toInt()];
            if (entry.id.isEmpty())
                go("finder:Utilities");
            else
                Catalog::launch(entry);
        } else
            open(path(index));
    }
    QFileSystemModel *fs = new QFileSystemModel(this);
    Filter *model = new Filter;
    QListWidget *places = new QListWidget;
    QListView *icons = new QListView;
    QTreeView *list = new QTreeView;
    QColumnView *columns = new QColumnView;
    QLabel *shared = new QLabel("   Shared Folder");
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
    QString path(QModelIndex i) const {
        return i.siblingAtColumn(0).data(QFileSystemModel::FilePathRole).toString();
    }
    QString selected() const { return path(view->currentIndex()); }
    QList<QUrl> selection() const {
        QList<QUrl> urls;
        for (auto i : view->selectionModel()->selectedIndexes())
            if (i.column() == 0 && !path(i).isEmpty())
                urls << QUrl::fromLocalFile(path(i));
        return urls;
    }
    void updateStatus() {
        if (!view)
            return;
        int n = model->rowCount(view->rootIndex());
        int count = view->selectionModel()->selectedRows().size();
        if (view == icons)
            count = view->selectionModel()->selectedIndexes().size();
        auto bytes = QStorageInfo(virtualFolder() ? QDir::homePath() : dir).bytesAvailable();
        QString summary = count ? QString("%1 of %2 selected").arg(count).arg(n)
                                : QString::number(n) + (n == 1 ? " item" : " items");
        info->setText(summary + QString(", %1 GB available").arg(bytes / 1e9, 0, 'f', 2));
        covers->update();
    }
    void travel(int distance) {
        int target = pos + distance;
        if (target < 0 || target >= history.size())
            return;
        if (!history[target].startsWith("finder:") && !QFileInfo(history[target]).isDir()) {
            problem("This folder no longer exists.");
            return;
        }
        pos = target;
        go(history[pos], false);
    }
    void go(QString target, bool record = true) {
        QFileInfo f(target);
        if (!target.startsWith("finder:") && (!f.isDir() || !f.isReadable())) {
            problem("Cannot open this folder.");
            return;
        }
        scan.stop();
        iterator.reset();
        apps.clear();
        dir = target.startsWith("finder:") ? target : QDir::cleanPath(f.absoluteFilePath());
        shared->setVisible(dir == "/mnt/glacier" || dir.startsWith("/mnt/glacier/"));
        for (auto a : localActions)
            a->setEnabled(!virtualFolder());
        zoom->setValue(virtualFolder() ? 96 : normalZoom);
        if (record && history.value(pos) != dir) {
            history = history.mid(0, pos + 1);
            history << dir;
            pos = history.size() - 1;
        }
        back->setEnabled(pos > 0);
        forward->setEnabled(pos + 1 < history.size());
        field->clear();
        model->updateQuery(dir, {});
        QModelIndex root;
        if (virtualFolder()) {
            populate();
            model->setSourceModel(collection);
        } else {
            model->setSourceModel(fs);
            root = model->mapFromSource(fs->setRootPath(dir));
        }
        for (auto v : QList<QAbstractItemView *>{icons, list, columns}) {
            v->setCurrentIndex({});
            v->setRootIndex(root);
        }
        setWindowIcon(virtualFolder() ? Finder::art(dir.endsWith("Utilities") ? "UtilitiesFolder"
                                                                              : "ApplicationsFolderIcon")
                                      : Finder::FileIcons().icon(f));
        setWindowTitle(virtualFolder() ? dir.mid(7) : f.fileName().isEmpty() ? "Glacier HD" : f.fileName());
        if (covers->isVisible() && model->rowCount(root))
            list->setCurrentIndex(model->index(0, 0, root));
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
        if (name == QDir::homePath() + "/Desktop/GlacierHD.desktop") {
            go("/");
            return;
        }
        if (name == QDir::homePath() + "/Desktop/TimeMachine.desktop") {
            QProcess::startDetached(bin("glacier-suite"), {"backup"});
            return;
        }
        auto mime = QMimeDatabase().mimeTypeForFile(f).name();
        const auto suite = bin("glacier-suite");
        const QMap<QString, QString> handlers = {{"text/calendar", "calendar"},
                                                 {"text/vcard", "contacts"},
                                                 {"text/x-vcard", "contacts"},
                                                 {"text/html", "browser"},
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
            detail->setSizes({365, 220});
            covers->sync();
            if (!list->currentIndex().isValid())
                list->setCurrentIndex(model->index(0, 0, list->rootIndex()));
        }
        zoom->setVisible(m == 0);
        view->setFocus();
        updateStatus();
    }
    bool eventFilter(QObject *object, QEvent *e) override {
        if (object == info->parent() && e->type() == QEvent::Resize)
            info->setGeometry(info->parentWidget()->rect().adjusted(110, 0, -110, 0));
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
            if ((k->key() == Qt::Key_Enter || k->key() == Qt::Key_Return) && !k->modifiers()) {
                activate(view->currentIndex());
                return true;
            }
        }
        return Window::eventFilter(object, e);
    }

  public:
    explicit Files(QString initial) : Window("Finder", 897, 648) {
        auto base = new QWidget;
        auto layout = new QVBoxLayout(base);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        setCentralWidget(base);
        auto strip = new QWidget;
        strip->setObjectName("tools");
        strip->setStyleSheet("#tools{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #bebebe,stop:1 "
                             "#a5a5a5);border-bottom:1px solid #636363;}");
        strip->setFixedHeight(31);
        auto tools = new QHBoxLayout(strip);
        tools->setContentsMargins(8, 0, 8, 5);
        tools->setSpacing(0);
        layout->addWidget(strip);
        setMinimumSize(660, 380);
        auto edit = menuBar()->addMenu("&Edit"), views = menuBar()->addMenu("&View"),
             nav = menuBar()->addMenu("&Go");
        action(file, "New Window", QKeySequence::New, [this] { launch("files", dir); });
        auto folder =
            action(file, "New Folder", QKeySequence("Ctrl+Shift+N"), [this] { changeName(true); });
        auto openAction =
            action(file, "Open", QKeySequence::Open, [this] { activate(view->currentIndex()); });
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
        tools->addWidget(new Finder::Segment(back, 0, strip));
        tools->addWidget(new Finder::Segment(forward, 1, strip));
        tools->addSpacing(8);
        action(nav, "Enclosing Folder", QKeySequence("Alt+Up"), [this] {
            go(virtualFolder() ? (dir == "finder:Utilities" ? "finder:Applications" : QDir::homePath())
                               : QFileInfo(dir).absolutePath());
        });
        action(nav, "Home", QKeySequence("Alt+Home"), [this] { go(QDir::homePath()); });
        for (auto location :
             QStringList{"Computer", "Desktop", "Applications", "Documents", "Downloads", "Utilities"}) {
            auto dest = location == "Computer" ? QString("/")
                        : location == "Applications" || location == "Utilities"
                            ? "finder:" + location
                            : QDir::homePath() + "/" + location;
            action(nav, location, {}, [this, dest] { go(dest); });
        }
        action(nav, "Network", {}, [] { QProcess::startDetached("/usr/bin/dolphin", {"remote:/"}); });
        action(nav, "Go to Folder…", QKeySequence("Ctrl+L"), [this] {
            auto path = QInputDialog::getText(this, "Go to Folder", "Location", QLineEdit::Normal,
                                              virtualFolder() ? QDir::homePath() : dir);
            if (path.startsWith("~/"))
                path.replace(0, 1, QDir::homePath());
            if (!path.isEmpty())
                go(QDir(virtualFolder() ? QDir::homePath() : dir).absoluteFilePath(path));
        });
        auto shell = action(nav, "Open in Terminal", QKeySequence("F4"), [this] { terminal(dir); });
        auto dolphin = action(nav, "Open in Dolphin", {},
                              [this] { QProcess::startDetached("/usr/bin/dolphin", {dir}); });
        auto group = new QActionGroup(this);
        QStringList labels{"Icons", "List", "Columns", "Cover Flow"};
        for (int i = 0; i < 4; i++) {
            auto a = action(views, labels[i], QKeySequence("Ctrl+" + QString::number(i + 1)),
                            [this, i] { mode(i); });
            a->setCheckable(true);
            group->addAction(a);
            tools->addWidget(new Finder::Segment(a, 2 + i, strip));
        }
        auto hidden = action(views, "Show Hidden Files", QKeySequence("Ctrl+H"),
                             [this] { fs->setFilter(fs->filter() ^ QDir::Hidden); });
        hidden->setCheckable(true);
        localActions = {folder, rename, trash, cut, paste, shell, dolphin, hidden};
        tools->addSpacing(8);
        auto actions = new QMenu("Action", this);
        actions->addActions({openAction, quick, folder, rename, trash, shell});
        auto settings = new Finder::Segment(actions->menuAction(), 6, strip);
        settings->setMenu(actions);
        settings->setPopupMode(QToolButton::InstantPopup);
        tools->addWidget(settings);
        tools->addStretch();
        field = new QLineEdit;
        field->setProperty("search", true);
        field->setClearButtonEnabled(true);
        field->setAccessibleName("Search this folder");
        field->setFixedSize(250, 22);
        field->setTextMargins(4, 0, 5, 0);
        QPixmap glass(16, 16);
        glass.fill(Qt::transparent);
        {
            QPainter p(&glass);
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(QPen(QColor("#616161"), 2.4, Qt::SolidLine, Qt::RoundCap));
            p.drawEllipse(QRectF(2, 2, 9, 9));
            p.drawLine(10, 10, 14, 14);
        }
        field->addAction(QIcon(glass), QLineEdit::LeadingPosition);
        tools->addWidget(field);
        action(edit, "Find", QKeySequence::Find, [this] {
            field->setFocus();
            field->selectAll();
        });
        action(views, "Toggle Toolbar", QKeySequence("Ctrl+Shift+T"),
               [strip] { strip->setVisible(!strip->isVisible()); });
        action(views, "Toggle Sidebar", QKeySequence("Ctrl+Alt+S"),
               [this] { places->setVisible(!places->isVisible()); });
        connect(&scan, &QTimer::timeout, this, [this] { scanBatch(); });
        connect(field, &QLineEdit::textChanged, this, [this](QString t) {
            model->updateQuery(dir, t);
            if (covers->isVisible() && !list->currentIndex().isValid())
                list->setCurrentIndex(model->index(0, 0, list->rootIndex()));
            updateStatus();
        });
        auto splitter = new QSplitter;
        layout->addWidget(splitter, 1);
        splitter->setHandleWidth(1);
        splitter->addWidget(places);
        auto content = new QWidget;
        auto body = new QVBoxLayout(content);
        body->setContentsMargins(0, 0, 0, 0);
        body->setSpacing(0);
        shared->setFixedHeight(24);
        shared->setStyleSheet("background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #797979,stop:1 "
                              "#494949);font:bold 12px 'Noto Sans';color:white;");
        body->addWidget(shared);
        body->addWidget(pages, 1);
        splitter->addWidget(content);
        splitter->setStretchFactor(1, 1);
        places->setStyleSheet("QListWidget{background:#dee5eb;border:none;}");
        places->setAccessibleName("Sidebar");
        places->setItemDelegate(new Finder::Sidebar(places));
        places->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        places->setMinimumWidth(115);
        places->setMaximumWidth(300);
        splitter->setSizes({135, 761});
        auto place = [this](QString name, QString path = {}, QIcon image = {}) {
            auto item = new QListWidgetItem(image, name, places);
            item->setData(Qt::UserRole, path);
            item->setSizeHint({110, path.isEmpty() ? 26 : 20});
            if (path.isEmpty())
                item->setFlags(Qt::ItemIsEnabled);
        };
        using Finder::art;
        place("DEVICES");
        place("Glacier HD", "/", art("GlacierHD.svg", "drive-harddisk"));
        for (auto v : QStorageInfo::mountedVolumes())
            if (v.rootPath().startsWith("/media/"))
                place(v.displayName(), v.rootPath(), icon("drive-removable-media"));
        place("SHARED");
        if (QFileInfo("/mnt/glacier").isDir())
            place("Glacier", "/mnt/glacier", art("GenericAirDiskIcon", "network-server"));
        place("Network", "remote:/", art("GenericNetworkIcon", "network-workgroup"));
        place("PLACES");
        auto home = QDir::homePath();
        place("Desktop", home + "/Desktop", art("ToolbarDesktopFolderIcon", "user-desktop"));
        place(QFileInfo(home).fileName(), home, art("HomeFolderIcon", "user-home"));
        place("Applications", "finder:Applications", art("ToolbarAppsFolderIcon", "applications-other"));
        for (auto name : QStringList{"Documents", "Downloads", "Movies", "Music", "Pictures"}) {
            if (QFileInfo(home + "/" + name).isDir())
                place(name, home + "/" + name,
                      art("Toolbar" + (name == "Movies" ? QString("Movie") : name) + "FolderIcon"));
        }
        place("Utilities", "finder:Utilities", art("ToolbarUtilitiesFolderIcon"));
        place("Trash", "trash:/", art("TrashIcon", "user-trash"));
        place("SEARCH FOR");
        for (auto name :
             QStringList{"Today", "Yesterday", "Past Week", "All Images", "All Movies", "All Documents"})
            place(name, "finder:" + name,
                  art(name.startsWith("All") ? "SmartFolderIcon" : "Clock", "edit-find"));
        connect(places, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
            auto target = item->data(Qt::UserRole).toString();
            if (target.isEmpty()) {
                bool hide = !item->data(Qt::UserRole + 1).toBool();
                item->setData(Qt::UserRole + 1, hide);
                for (int n = places->row(item) + 1;
                     n < places->count() && !places->item(n)->data(Qt::UserRole).toString().isEmpty(); ++n)
                    places->item(n)->setHidden(hide);
            } else if (target.endsWith(":/"))
                QProcess::startDetached("/usr/bin/dolphin", {target});
            else
                go(target);
        });
        static Finder::FileIcons provider;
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
        detail->setChildrenCollapsible(false);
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
            connect(v, &QAbstractItemView::doubleClicked, this, [this](QModelIndex i) { activate(i); });
        }
        icons->setViewMode(QListView::IconMode);
        icons->setMovement(QListView::Static);
        icons->setResizeMode(QListView::Adjust);
        icons->setWordWrap(true);
        icons->setSpacing(0);
        icons->setItemDelegate(new Finder::Grid(icons));
        icons->setAccessibleName("Icon view");
        icons->setGridSize({178, 180});
        icons->setIconSize({128, 128});
        list->setHeader(new Finder::Header(Qt::Horizontal, list));
        list->setRootIsDecorated(false);
        list->setItemsExpandable(false);
        list->setAlternatingRowColors(true);
        list->setSortingEnabled(true);
        list->sortByColumn(0, Qt::AscendingOrder);
        list->header()->moveSection(3, 1);
        list->header()->setStretchLastSection(true);
        list->setColumnWidth(0, 285);
        list->setColumnWidth(3, 181);
        list->setColumnWidth(1, 97);
        list->setIconSize({16, 16});
        list->setStyleSheet(
            "QTreeView{font-size:12px;alternate-background-color:#edf3ff;selection-background-color:#"
            "3975d8;selection-color:white;} QTreeView::item{height:18px;} "
            "QHeaderView::section{font-size:11px;padding-left:7px;height:16px;border:none;border-right:1px "
            "solid #bcbcbc;border-bottom:1px solid "
            "#bababa;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #fff,stop:1 #dfdfdf);}");
        for (auto v : QList<QAbstractItemView *>{icons, list, columns})
            connect(v->selectionModel(), &QItemSelectionModel::selectionChanged, this,
                    [this] { updateStatus(); });
        list->setSelectionBehavior(QAbstractItemView::SelectRows);
        connect(list->selectionModel(), &QItemSelectionModel::currentChanged, covers,
                [this] { covers->sync(); });
        covers->open = [this] { activate(list->currentIndex()); };
        covers->step = [this](int d) {
            int n = model->rowCount(list->rootIndex());
            if (n)
                list->setCurrentIndex(
                    model->index(qBound(0, list->currentIndex().row() + d, n - 1), 0, list->rootIndex()));
        };
        connect(fs, &QFileSystemModel::directoryLoaded, this, [this] {
            if (covers->isVisible() && !list->currentIndex().isValid())
                list->setCurrentIndex(model->index(0, 0, list->rootIndex()));
            updateStatus();
        });
        connect(model, &QAbstractItemModel::rowsInserted, this, [this] { updateStatus(); });
        connect(model, &QAbstractItemModel::rowsRemoved, this, [this] { updateStatus(); });
        auto footer = new QWidget;
        footer->setObjectName("footer");
        footer->setFixedHeight(23);
        footer->setStyleSheet(
            "#footer{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #c9c9c9,stop:1 "
            "#a6a6a6);border-top:1px solid #747474;} QLabel{font-size:11px;}");
        auto bottom = new QHBoxLayout(footer);
        bottom->setContentsMargins(8, 0, 3, 0);
        bottom->setSpacing(4);
        auto toggle = new QToolButton;
        toggle->setText("▦");
        toggle->setAutoRaise(true);
        toggle->setAccessibleName("Toggle sidebar");
        toggle->setFixedSize(19, 19);
        connect(toggle, &QToolButton::clicked, this, [this] { places->setVisible(!places->isVisible()); });
        bottom->addWidget(toggle);
        bottom->addStretch();
        info->setAlignment(Qt::AlignCenter);
        layout->addWidget(footer);
        zoom->setRange(32, 160);
        zoom->setValue(normalZoom);
        zoom->setAccessibleName("Icon size");
        zoom->setFixedWidth(81);
        connect(zoom, &QSlider::valueChanged, this, [this](int n) {
            if (!virtualFolder())
                normalZoom = n;
            icons->setIconSize({n, n});
            icons->setGridSize({qMax(101, n + 50), n + 52});
        });
        bottom->addWidget(zoom);
        zoom->setStyleSheet("QSlider::groove:horizontal{height:4px;border:1px solid "
                            "#666;border-radius:2px;background:#858585;} "
                            "QSlider::handle:horizontal{width:10px;margin:-4px 0;border:1px solid "
                            "#818181;border-radius:6px;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:"
                            "0 white,stop:1 #aaa);}");
        auto grip = new QSizeGrip(this);
        grip->setFixedSize(15, 15);
        bottom->addWidget(grip);
        info->setParent(footer);
        info->setAttribute(Qt::WA_TransparentForMouseEvents);
        footer->installEventFilter(this);
        finish();
        group->actions().first()->trigger();
        go(initial.startsWith("finder:") || QFileInfo(initial).isDir() ? initial : home);
        auto request = qApp->arguments().value(3);
        if (request == "GoTo")
            QTimer::singleShot(0, this, [nav] {
                for (auto a : nav->actions())
                    if (a->text() == "Go to Folder…")
                        a->trigger();
            });
        if (request == "Find")
            field->setFocus();
        if (request == "NewFolder")
            QTimer::singleShot(0, folder, &QAction::trigger);
        if (request == "About")
            QTimer::singleShot(0, this, [this] {
                QMessageBox::about(this, "About Finder", "Glacier Finder\nDebian • Qt 6 • KDE Frameworks");
            });
        int modeNumber = QStringList{"Icons", "List", "Columns", "Flow"}.indexOf(request);
        if (modeNumber >= 0)
            group->actions()[modeNumber]->trigger();
    }
};
} // namespace
Window *files(QString path) { return new Files(path); }
} // namespace Glacier

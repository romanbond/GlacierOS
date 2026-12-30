#include "window.h"
#include <QPdfView>
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QPdfSearchModel>

namespace Glacier {
namespace {
class Thumbnails final : public QAbstractListModel {
    QPdfDocument *pdf;
    mutable QCache<int, QPixmap> cache{40};

  public:
    explicit Thumbnails(QPdfDocument *d) : QAbstractListModel(d), pdf(d) {}
    int rowCount(const QModelIndex &parent = {}) const override {
        return parent.isValid() ? 0 : pdf->pageCount();
    }
    QVariant data(const QModelIndex &i, int role) const override {
        int page = i.row();
        if (role == Qt::DisplayRole)
            return QString::number(page + 1);
        if (role == Qt::DecorationRole) {
            if (!cache.contains(page)) {
                auto bounds = pdf->pagePointSize(page).toSize().scaled(96, 120, Qt::KeepAspectRatio);
                cache.insert(page, new QPixmap(QPixmap::fromImage(pdf->render(page, bounds))));
            }
            return *cache.object(page);
        }
        return {};
    }
};
class Viewer final : public Window {
    QPdfDocument *pdf = new QPdfDocument(this);
    QPdfView *book = new QPdfView;
    QPdfSearchModel *matches = new QPdfSearchModel(this);
    QListView *side = new QListView;
    QScrollArea *canvas = new QScrollArea;
    QLabel *photo = new QLabel;
    QStackedWidget *stack = new QStackedWidget;
    QImage image;
    QLabel *info = new QLabel;
    QLineEdit *field;
    QAction *previous, *next, *rotate, *exportAs, *sidebar, *print;
    QSpinBox *number = new QSpinBox;
    bool fit = true;
    double scale = 1;
    int match = -1;
    QString path;
    void refresh() {
        if (image.isNull())
            return;
        if (fit)
            scale = qMin(1., qMin((canvas->viewport()->width() - 24.) / image.width(),
                                  (canvas->viewport()->height() - 24.) / image.height()));
        scale = qBound(0.001, scale, 16.);
        photo->resize(image.size() * scale);
        info->setText(QString("%1 × %2 pixels     •     %3%")
                          .arg(image.width())
                          .arg(image.height())
                          .arg(scale * 100, 0, 'f', 1));
    }
    bool eventFilter(QObject *object, QEvent *e) override {
        if (object == canvas->viewport() && e->type() == QEvent::Resize)
            refresh();
        return false;
    }
    void zoom(double by) {
        if (!image.isNull()) {
            fit = by == 0;
            scale = by == 1 ? 1 : scale * by;
            refresh();
        } else if (pdf->pageCount()) {
            auto factor = book->zoomFactor();
            book->setZoomMode(by == 0 ? QPdfView::ZoomMode::FitInView : QPdfView::ZoomMode::Custom);
            if (by != 0)
                book->setZoomFactor(by == 1 ? 1 : qBound(.15, factor * by, 8.));
        }
    }
    void jump(int page) {
        if (page >= 0 && page < pdf->pageCount())
            book->pageNavigator()->jump(page, QPointF());
    }
    void selectPage(int page) {
        previous->setEnabled(page > 0);
        next->setEnabled(page + 1 < pdf->pageCount());
        QSignalBlocker b(number);
        number->setValue(page + 1);
        side->setCurrentIndex(side->model()->index(page, 0));
        info->setText(QString("Page %1 of %2").arg(page + 1).arg(pdf->pageCount()));
    }
    void openDialog() {
        auto file = QFileDialog::getOpenFileName(
            this, "Open Image or PDF", QDir::homePath(),
            "Images and PDF (*.pdf *.png *.jpg *.jpeg *.bmp *.gif *.webp *.tif *.tiff);;All files (*)");
        if (file.isEmpty())
            return;
        if (path.isEmpty())
            load(file);
        else
            launch("viewer", file);
    }
    void saveCopy() {
        QString file =
            QFileDialog::getSaveFileName(this, "Export Image", QFileInfo(path).completeBaseName() + ".png",
                                         "PNG (*.png);;JPEG (*.jpg *.jpeg)");
        if (file.isEmpty())
            return;
        auto ext = QFileInfo(file).suffix().toLower();
        if (!QStringList{"png", "jpg", "jpeg"}.contains(ext)) {
            problem("Use a PNG or JPEG file name.");
            return;
        }
        QSaveFile out(file);
        if (!out.open(QIODevice::WriteOnly) || !image.save(&out, ext.toLatin1().constData()) ||
            !out.commit())
            problem("Cannot export this image.");
    }
    void printDocument() {
        QPrinter device;
        int count = qMax(1, pdf->pageCount());
        QPrintDialog dialog(&device, this);
        dialog.setMinMax(1, count);
        if (!dialog.exec())
            return;
        QPainter p(&device);
        if (!p.isActive()) {
            problem("Cannot start this printer.");
            return;
        }
        int first = qMax(1, device.fromPage()), last = device.toPage() ? device.toPage() : count;
        for (int n = first; n <= last; n++) {
            if (n > first && !device.newPage())
                break;
            auto frame = p.viewport();
            auto img = image.isNull() ? pdf->render(n - 1, pdf->pagePointSize(n - 1).toSize().scaled(
                                                               2400, 3200, Qt::KeepAspectRatio))
                                      : image;
            QRect target(QPoint(), img.size().scaled(frame.size(), Qt::KeepAspectRatio));
            target.moveCenter(frame.center());
            p.drawImage(target, img);
        }
    }

  public:
    Viewer() : Window("Preview", 808, 585) {
        toolbar();
        auto view = menuBar()->addMenu("&View"), tools = menuBar()->addMenu("&Tools");
        auto open = action(file, "Open…", QKeySequence::Open, [this] { openDialog(); });
        exportAs = action(file, "Export Image…", QKeySequence::SaveAs, [this] { saveCopy(); });
        print = action(file, "Print…", QKeySequence::Print, [this] { printDocument(); });
        sidebar = action(view, "Thumbnails", QKeySequence("Ctrl+Alt+1"),
                         [this] { side->setVisible(!side->isVisible()); });
        tool(sidebar, "▥", "view-sidetree");
        bar->addSeparator();
        previous =
            action(view, "Previous Page", QKeySequence("Ctrl+Left"), [this] { jump(number->value() - 2); });
        next = action(view, "Next Page", QKeySequence("Ctrl+Right"), [this] { jump(number->value()); });
        tool(previous, "◀");
        tool(next, "▶");
        number->setFixedSize(66, 24);
        number->setMinimum(1);
        number->setKeyboardTracking(false);
        bar->addWidget(number);
        connect(number, &QSpinBox::valueChanged, this, [this](int n) { jump(n - 1); });
        bar->addSeparator();
        tool(action(view, "Zoom Out", QKeySequence::ZoomOut, [this] { zoom(.8); }), "−", "zoom-out");
        tool(action(view, "Zoom In", QKeySequence::ZoomIn, [this] { zoom(1.25); }), "+", "zoom-in");
        tool(action(view, "Actual Size", QKeySequence("Ctrl+0"), [this] { zoom(1); }), "1:1");
        tool(action(view, "Fit to Window", QKeySequence("Ctrl+9"), [this] { zoom(0); }), "Fit");
        bar->addSeparator();
        rotate = action(tools, "Rotate Right", QKeySequence("Ctrl+R"), [this] {
            image = image.transformed(QTransform().rotate(90));
            photo->setPixmap(QPixmap::fromImage(image));
            refresh();
        });
        tool(rotate, "↻", "object-rotate-right");
        stretch();
        field = search("Search PDF");
        connect(field, &QLineEdit::textChanged, this, [this](QString t) {
            match = -1;
            matches->setSearchString(t);
        });
        connect(field, &QLineEdit::returnPressed, this, [this] {
            if (matches->count()) {
                match = (match + 1) % matches->count();
                book->setCurrentSearchResultIndex(match);
                book->pageNavigator()->jump(matches->resultAtIndex(match));
            } else
                statusBar()->showMessage("No matches", 1500);
        });
        auto split = new QSplitter;
        setCentralWidget(split);
        split->addWidget(side);
        split->addWidget(stack);
        split->setHandleWidth(1);
        side->setViewMode(QListView::IconMode);
        side->setMovement(QListView::Static);
        side->setIconSize({96, 120});
        side->setGridSize({130, 158});
        side->setUniformItemSizes(true);
        side->setMinimumWidth(148);
        side->setStyleSheet("QListView{background:#d7dfe8;border:none;}");
        split->setSizes({154, 654});
        split->setStretchFactor(1, 1);
        auto start = new QWidget;
        auto v = new QVBoxLayout(start);
        v->addStretch();
        auto thumb = new QLabel;
        thumb->setPixmap(icon("glacier-viewer").pixmap(120, 120));
        v->addWidget(thumb, 0, Qt::AlignCenter);
        auto choose = new QPushButton("Open Image or PDF…");
        v->addWidget(choose, 0, Qt::AlignCenter);
        connect(choose, &QPushButton::clicked, open, &QAction::trigger);
        v->addStretch();
        stack->addWidget(start);
        stack->addWidget(canvas);
        stack->addWidget(book);
        canvas->setWidget(photo);
        photo->setScaledContents(true);
        canvas->setAlignment(Qt::AlignCenter);
        canvas->viewport()->installEventFilter(this);
        canvas->setStyleSheet("QScrollArea{background:#44464a;border:none;}");
        book->setPageMode(QPdfView::PageMode::MultiPage);
        book->setZoomMode(QPdfView::ZoomMode::FitToWidth);
        connect(side, &QListView::clicked, this, [this](QModelIndex i) { jump(i.row()); });
        connect(book->pageNavigator(), &QPdfPageNavigator::currentPageChanged, this, [this](int n) {
            if (side->model())
                selectPage(n);
        });
        for (auto a : {previous, next, sidebar, rotate, exportAs, print})
            a->setEnabled(false);
        number->setEnabled(false);
        field->setEnabled(false);
        side->hide();
        info->setAlignment(Qt::AlignCenter);
        statusBar()->addWidget(info, 1);
        finish();
        setAcceptDrops(true);
    }
    void dragEnterEvent(QDragEnterEvent *event) override {
        if (event->mimeData()->hasUrls() && event->mimeData()->urls().first().isLocalFile())
            event->acceptProposedAction();
    }
    void dropEvent(QDropEvent *event) override {
        auto name = event->mimeData()->urls().first().toLocalFile();
        if (path.isEmpty())
            load(name);
        else
            launch("viewer", name);
    }
    void load(QString name) {
        if (name.isEmpty())
            return;
        if (!QFileInfo(name).isFile()) {
            problem("Choose a local file.");
            return;
        }
        if (QMimeDatabase().mimeTypeForFile(name).name() == "application/pdf") {
            if (pdf->load(name) != QPdfDocument::Error::None || !pdf->pageCount()) {
                problem("Cannot open this PDF.");
                pdf->close();
                return;
            }
            side->setModel(new Thumbnails(pdf));
            side->show();
            sidebar->setEnabled(true);
            number->setMaximum(pdf->pageCount());
            number->setEnabled(true);
            field->setEnabled(true);
            stack->setCurrentWidget(book);
            book->setDocument(pdf);
            matches->setDocument(pdf);
            book->setSearchModel(matches);
            selectPage(0);
        } else {
            QImageReader r(name);
            r.setAutoTransform(true);
            auto s = r.size();
            if (!s.isValid() || qint64(s.width()) * s.height() > 60000000 || (image = r.read()).isNull()) {
                problem("Cannot decode this image. Use a supported image up to 60 megapixels.");
                return;
            }
            stack->setCurrentWidget(canvas);
            photo->setPixmap(QPixmap::fromImage(image));
            rotate->setEnabled(true);
            exportAs->setEnabled(true);
            refresh();
        }
        path = name;
        print->setEnabled(true);
        setWindowTitle(QFileInfo(name).fileName());
    }
};
} // namespace
Window *viewer(QString path) {
    auto w = new Viewer;
    w->load(path);
    return w;
}
} // namespace Glacier

#include "../applications/core/window.h"
#include <QPdfDocument>
#include <QPdfPageNavigator>
#include <QPdfView>
#include <QtTest>

using namespace Glacier;
class CoreTest : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString text, png, pdf;
    QAction *findAction(Window *w, const QString &name) {
        for (auto a : w->findChildren<QAction *>())
            if (a->text() == name)
                return a;
        return nullptr;
    }
    void capture(QWidget *w, QString mode) {
        auto dest = qEnvironmentVariable("GLACIER_CAPTURES");
        if (dest.isEmpty())
            return;
        QTest::qWait(150);
        QVERIFY(w->grab().save(dest + "/" + mode + ".png"));
    }
  private slots:
    void initTestCase() {
        QVERIFY(dir.isValid());
        text = dir.filePath("Avalanche.txt");
        png = dir.filePath("Summit.png");
        pdf = dir.filePath("Field Guide.pdf");
        QFile f(text);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("Glacier\r\n");
        f.close();
        QImage image(200, 100, QImage::Format_RGB32);
        image.fill(QColor("#497eb7"));
        QVERIFY(image.save(png));
        QPdfWriter writer(pdf);
        writer.setResolution(96);
        QPainter p(&writer);
        p.setFont(QFont("Noto Sans", 25));
        p.drawText(80, 100, "The Glacier Field Guide");
        p.drawImage(QRect(80, 180, 580, 290), image);
        QVERIFY(writer.newPage());
        p.drawText(80, 100, "Chapter 2");
        p.end();
    }
    void fileManager() {
        std::unique_ptr<Window> w(files(dir.path()));
        w->show();
        auto pages = w->findChild<QStackedWidget *>();
        QVERIFY(pages);
        auto icons = qobject_cast<QListView *>(pages->widget(0));
        QVERIFY(icons);
        QTRY_COMPARE(icons->model()->rowCount(icons->rootIndex()), 3);
        auto find = w->findChild<QLineEdit *>();
        QVERIFY(find);
        find->setText("Summit");
        QCOMPARE(icons->model()->rowCount(icons->rootIndex()), 1);
        find->clear();
        for (auto name : {"List", "Columns", "Cover Flow", "Icons"}) {
            auto a = findAction(w.get(), name);
            QVERIFY(a);
            a->trigger();
            QVERIFY(a->isChecked());
            if (QString(name) == "Cover Flow")
                capture(w.get(), "cover");
        }
        QDir root(dir.path());
        QVERIFY(root.mkdir("Copy test"));
        QTRY_COMPARE(icons->model()->rowCount(icons->rootIndex()), 4);
        find->setText("Summit");
        auto at = icons->model()->index(0, 0, icons->rootIndex());
        icons->setCurrentIndex(at);
        auto rename = findAction(w.get(), "Rename");
        QVERIFY(rename);
        QTimer::singleShot(80, this, [] {
            auto d = qobject_cast<QInputDialog *>(qApp->activeModalWidget());
            if (d) {
                d->setTextValue("Renamed.txt");
                d->accept();
            }
        });
        auto before = at.data().toString();
        rename->trigger();
        QVERIFY(QFileInfo::exists(dir.filePath("Renamed.txt")));
        QVERIFY(QFile::rename(dir.filePath("Renamed.txt"), dir.filePath(before)));
        QTRY_COMPARE(icons->model()->rowCount(icons->rootIndex()), 1);
        icons->setCurrentIndex(icons->model()->index(0, 0, icons->rootIndex()));
        findAction(w.get(), "Copy")->trigger();
        find->setText("Copy test");
        icons->setCurrentIndex(icons->model()->index(0, 0, icons->rootIndex()));
        findAction(w.get(), "Open")->trigger();
        QCOMPARE(w->windowTitle(), QString("Copy test"));
        findAction(w.get(), "Paste")->trigger();
        QTRY_VERIFY(root.exists("Copy test/Summit.png"));
        findAction(w.get(), "Back")->trigger();
        QCOMPARE(w->windowTitle(), root.dirName());
    }
    void finderViews() {
        QTemporaryDir local;
        QVERIFY(local.isValid());
        QImage test(80, 48, QImage::Format_RGB32);
        for (int i = 1; i <= 12; ++i) {
            test.fill(QColor::fromHsv(i * 24, 160, 240));
            QVERIFY(test.save(local.filePath(QString("Image %1.png").arg(i))));
        }
        std::unique_ptr<Window> w(files(local.path()));
        w->show();
        auto pages = w->findChild<QStackedWidget *>();
        auto icons = qobject_cast<QListView *>(pages->widget(0));
        auto sidebar = w->findChild<QListWidget *>();
        auto detail = qobject_cast<QSplitter *>(pages->widget(1));
        QVERIFY(icons && sidebar && detail);
        auto list = qobject_cast<QTreeView *>(detail->widget(1));
        QVERIFY(list);
        QTRY_COMPARE(icons->model()->rowCount(icons->rootIndex()), 12);
        auto second = icons->model()->index(1, 0, icons->rootIndex());
        QCOMPARE(second.data().toString(), "Image 2.png");
        icons->setCurrentIndex(second);
        findAction(w.get(), "Cover Flow")->trigger();
        QCOMPARE(list->currentIndex(), second);
        QCOMPARE(list->header()->visualIndex(3), 1);
        auto flow = detail->widget(0);
        QTest::keyClick(list, Qt::Key_Right);
        QCOMPARE(list->currentIndex().row(), 2);
        QTest::mouseClick(flow, Qt::LeftButton, Qt::NoModifier, {flow->width() / 2, flow->height() - 24});
        QVERIFY(list->currentIndex().row() >= 5);
        auto search = w->findChild<QLineEdit *>();
        search->setText("no matches");
        QCOMPARE(list->model()->rowCount(list->rootIndex()), 0);
        search->clear();
        findAction(w.get(), "Icons")->trigger();
        auto apps = sidebar->findItems("Applications", Qt::MatchExactly);
        QCOMPARE(apps.size(), 1);
        QTest::mouseClick(sidebar->viewport(), Qt::LeftButton, Qt::NoModifier,
                          sidebar->visualItemRect(apps.first()).center());
        QCOMPARE(w->windowTitle(), "Applications");
        QVERIFY(!findAction(w.get(), "Move to Trash")->isEnabled());
        search->setText("Utilities");
        QCOMPARE(icons->model()->rowCount(), 1);
        icons->setCurrentIndex(icons->model()->index(0, 0));
        findAction(w.get(), "Open")->trigger();
        QCOMPARE(w->windowTitle(), "Utilities");
        findAction(w.get(), "Back")->trigger();
        findAction(w.get(), "Back")->trigger();
        QCOMPARE(w->windowTitle(), QDir(local.path()).dirName());
        QTRY_COMPARE(icons->model()->rowCount(icons->rootIndex()), 12);
        QVERIFY(findAction(w.get(), "Move to Trash")->isEnabled());
        auto slider = w->findChild<QSlider *>();
        QVERIFY(slider);
        slider->setValue(72);
        QCOMPARE(icons->iconSize(), QSize(72, 72));
    }
    void editorRoundTrip() {
        std::unique_ptr<Window> w(editor(text));
        QVERIFY(w);
        w->show();
        auto t = w->findChild<QTextEdit *>();
        QVERIFY(t);
        QCOMPARE(t->toPlainText(), QString("Glacier\n"));
        t->moveCursor(QTextCursor::End);
        t->insertPlainText("Alpine lake");
        auto save = findAction(w.get(), "Save");
        QVERIFY(save);
        save->trigger();
        QFile f(text);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("Glacier\r\nAlpine lake"));
        QVERIFY(!t->document()->isModified());
        t->selectAll();
        findAction(w.get(), "Bold")->trigger();
        QVERIFY(t->fontWeight() >= QFont::Bold);
        capture(w.get(), "text");
    }
    void calculation() {
        std::unique_ptr<Window> w(calculator());
        w->show();
        auto display = w->findChild<QLineEdit *>();
        QVERIFY(display);
        QTest::keyClicks(display, "(7+5)*3=");
        QCOMPARE(display->text(), QString("36"));
        QTest::keyClicks(display, "+6=");
        QCOMPARE(display->text(), QString("42"));
        findAction(w.get(), "Paper Tape")->trigger();
        capture(w.get(), "tape");
        QCOMPARE(w->findChild<QListWidget *>()->count(), 2);
        QTest::keyClicks(display, "/0=");
        QCOMPARE(display->text(), QString("Error"));
    }
    void documents() {
        std::unique_ptr<Window> w(viewer(pdf));
        w->show();
        auto book = w->findChild<QPdfView *>();
        QVERIFY(book);
        QCOMPARE(book->document()->pageCount(), 2);
        auto next = findAction(w.get(), "Next Page");
        QVERIFY(next && next->isEnabled());
        next->trigger();
        QTRY_COMPARE(book->pageNavigator()->currentPage(), 1);
        findAction(w.get(), "Previous Page")->trigger();
        QTRY_COMPARE(book->pageNavigator()->currentPage(), 0);
        capture(w.get(), "pdf");
        std::unique_ptr<Window> img(viewer(png));
        img->show();
        auto rotate = findAction(img.get(), "Rotate Right");
        QVERIFY(rotate && rotate->isEnabled());
        rotate->trigger();
        auto canvas = img->findChild<QScrollArea *>();
        QVERIFY(canvas);
        QCOMPARE(qobject_cast<QLabel *>(canvas->widget())->pixmap().size(), QSize(100, 200));
    }
    void settings() {
        std::unique_ptr<Window> w(preferences({}));
        w->show();
        auto field = w->findChild<QLineEdit *>();
        QVERIFY(field);
        field->setText("dock");
        auto b = w->findChild<QToolButton *>("dock");
        QVERIFY(b && b->isEnabled());
        QVERIFY(!w->findChild<QToolButton *>("mouse")->isEnabled());
        b->click();
        QCOMPARE(w->windowTitle(), QString("Dock"));
        findAction(w.get(), "Show All")->trigger();
        QVERIFY(field->text().isEmpty());
    }
};
QTEST_MAIN(CoreTest)
#include "core.moc"

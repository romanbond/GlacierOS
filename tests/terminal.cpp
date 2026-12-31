#include "../applications/terminal/terminal.h"
#include <QtTest>

class TerminalCheck final : public QObject {
    Q_OBJECT
  private slots:
    void sessions() {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        qputenv("HOME", home.path().toUtf8());
        qputenv("HISTFILE", "/dev/null");
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
        QCoreApplication::setOrganizationName("GlacierTest");
        QCoreApplication::setApplicationName("ConsoleTest");
        auto window = new Terminal(home.path());
        window->show();
        auto tabs = window->findChild<QTabWidget *>();
        auto first = static_cast<Page *>(tabs->currentWidget());
        QTRY_VERIFY(first->getShellPID() > 0);
        QVERIFY(!tabs->tabBar()->isVisible());
        QString output;
        connect(first, &QTermWidget::receivedData, this,
                [&output](const QString &text) { output += text; });
        first->sendText("stty size\n");
        QTRY_VERIFY2(output.contains("24 80"), qPrintable(output));
        QCOMPARE(first->directory(), home.path());
        QCOMPARE(first->grab().toImage().pixelColor(120, 150), QColor("#ffffff"));
        QTest::keyClick(first, Qt::Key_T, Qt::ControlModifier | Qt::ShiftModifier);
        QTRY_COMPARE(tabs->count(), 2);
        QVERIFY(tabs->tabBar()->isVisible());
        auto next = static_cast<Page *>(tabs->currentWidget());
        QTRY_VERIFY(next->getShellPID() > 0);
        QVERIFY(first->getShellPID() != next->getShellPID());
        QTimer::singleShot(100, window, [] {
            auto dialog = QApplication::activeModalWidget();
            if (!dialog)
                return;
            auto list = dialog->findChild<QListWidget *>();
            auto controls = dialog->findChild<QDialogButtonBox *>();
            QVERIFY(list && controls);
            QCOMPARE(list->count(), 8);
            list->setCurrentRow(6);
            for (auto b : dialog->findChildren<QPushButton *>())
                if (b->text() == "Default")
                    b->click();
            controls->button(QDialogButtonBox::Ok)->click();
        });
        window->preferences();
        QCOMPARE(next->profile.name, "Pro");
        QTRY_COMPARE(next->grab().toImage().pixelColor(120, 150), QColor("#171717"));
        Preferences saved;
        saved.transfer(false);
        QCOMPARE(saved.initial, 6);
        QCOMPARE(first->profile.name, "Basic");
        next->sendText("exit\n");
        QTRY_COMPARE(tabs->count(), 1);
        QVERIFY(!tabs->tabBar()->isVisible());
        QCOMPARE(tabs->currentWidget(), first);
        QTRY_COMPARE(first->screenLinesCount(), 24);
        QCOMPARE(first->screenColumnsCount(), 80);
        window->newTab();
        QTRY_COMPARE(tabs->count(), 2);
        auto reopened = static_cast<Page *>(tabs->currentWidget());
        QTRY_VERIFY(reopened->getShellPID() > 0);
        QCOMPARE(reopened->profile.name, "Pro");
        QTest::mouseClick(tabs->cornerWidget(), Qt::LeftButton);
        QTRY_COMPARE(tabs->count(), 3);
        auto third = static_cast<Page *>(tabs->currentWidget());
        QTRY_VERIFY(third->getShellPID() > 0);
        QTest::mouseClick(tabs->tabBar()->tabButton(2, QTabBar::LeftSide), Qt::LeftButton);
        QTRY_COMPARE(tabs->count(), 2);
        reopened->sendText("exit\n");
        QTRY_COMPARE(tabs->count(), 1);
        QPointer<QWidget> guard(window);
        first->sendText("exit\n");
        QTRY_VERIFY(guard.isNull());
    }
};
QTEST_MAIN(TerminalCheck)
#include "terminal.moc"

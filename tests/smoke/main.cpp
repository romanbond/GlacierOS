#include <KAboutData>
#include <QApplication>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    KAboutData about("glacier-smoke", "Glacier", "0.1");
    QPushButton button(about.displayName());
    QSignalSpy clicked(&button, &QPushButton::clicked);
    QTest::mouseClick(&button, Qt::LeftButton);
    return clicked.count() == 1 && button.text() == "Glacier" ? 0 : 1;
}

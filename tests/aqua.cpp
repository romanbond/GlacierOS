#include "aqua.h"
#include <QtWidgets>
#include <QtTest>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    auto style=new Aqua;
    app.setStyle(style);
    QCheckBox box("Preview");
    box.resize(box.sizeHint()); box.show();
    QTest::mouseClick(&box,Qt::LeftButton);
    if(!box.isChecked()) return 1;
    QPushButton button("Save");
    button.setDefault(true); button.resize(button.sizeHint());
    auto aqua=button.grab().toImage();
    style->setGraphite(true);
    if(aqua==button.grab().toImage()) return 2;
    QProgressBar meter;
    meter.setValue(60);
    auto partial=meter.grab().toImage();
    meter.setValue(100);
    if(partial==meter.grab().toImage()) return 3;
    return 0;
}

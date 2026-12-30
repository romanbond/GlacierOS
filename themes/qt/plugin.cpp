#include "aqua.h"
#include <QStylePlugin>
void installDolphinPreview();

class GlacierPlugin final : public QStylePlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QStyleFactoryInterface" FILE "style.json")
public:
    QStyle *create(const QString &key) override {
#ifdef GLACIER_INTERACTION
        installDolphinPreview();
#endif
        if (key.toLower() == "glacieraqua") return new Aqua;
        if (key.toLower() == "glaciergraphite") return new Aqua(true);
        return nullptr;
    }
};
#include "plugin.moc"

#include "window.h"
using namespace Glacier;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    const auto args = app.arguments();
    const QString mode = args.value(1), path = args.value(2);
    const QMap<QString, QString> names = {{"files", "Finder"},
                                          {"preferences", "System Preferences"},
                                          {"editor", "Text Editor"},
                                          {"calculator", "Calculator"},
                                          {"viewer", "Preview"}};
    if (!names.contains(mode))
        return 2;
    app.setOrganizationName("Glacier");
    app.setApplicationName("glacier-" + mode);
    app.setApplicationDisplayName(names[mode]);
    app.setDesktopFileName("org.glacier." + mode);
    app.setWindowIcon(icon("glacier-" + mode));
    Window *w = mode == "files"         ? files(path)
                : mode == "preferences" ? preferences(path)
                : mode == "editor"      ? editor(path)
                : mode == "calculator"  ? calculator()
                                        : viewer(path);
    if (!w)
        return 1;
    w->show();
    return app.exec();
}

#pragma once
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <QtWidgets>

namespace Glacier::Catalog {
struct Entry {
    QString name, id, image;
    bool utility = false;
    QIcon icon() const {
        QString base = QDir::homePath() + "/.local/share/";
        QString file = image.endsWith(".svg")
                           ? base + "plasma/plasmoids/org.glacier.dock/contents/ui/" + image
                           : base + "glacier-private/icons/" + image + ".png";
        if (QFileInfo::exists(file)) {
            if (id != "org.glacier.calendar")
                return QIcon(file);
            QPixmap face = QIcon(file).pixmap(256, 256);
            QPainter p(&face);
            p.scale(face.width() / 128., face.height() / 128.);
            p.translate(64, 64);
            p.rotate(-10);
            p.translate(-64, -64);
            QFont font("DejaVu Sans");
            font.setPixelSize(14);
            font.setBold(true);
            p.setFont(font);
            p.setPen(Qt::white);
            auto day = QDate::currentDate();
            p.drawText(QRect(13, 24, 100, 22), Qt::AlignCenter, day.toString("MMM").toUpper());
            font.setPixelSize(55);
            p.setFont(font);
            p.setPen(QColor("#282531"));
            p.drawText(QRect(13, 40, 100, 65), Qt::AlignCenter, day.toString("d"));
            p.end();
            return QIcon(face);
        }
        auto app = KService::serviceByDesktopName(id);
        return QIcon::fromTheme(app ? app->icon() : "folder");
    }
};
inline QList<Entry> entries(bool utilities = false) {
    const QList<Entry> catalog{{"Address Book", "org.glacier.contacts", "book.svg"},
                               {"App Store", "org.kde.discover", "appStore"},
                               {"Browser", "org.glacier.browser", "Safari"},
                               {"Calculator", "org.glacier.calculator", "Calculator"},
                               {"Calendar", "org.glacier.calendar", "date.svg"},
                               {"Chat", "im.kaidan.kaidan", "chat.svg"},
                               {"Dashboard", "org.glacier.dashboard", "Dashboard"},
                               {"Mail", "org.glacier.mail", "Mail"},
                               {"Music", "org.glacier.music", "iTunes"},
                               {"Photo Booth", "org.glacier.booth", "PhotoBooth"},
                               {"Photos", "org.glacier.photos", ""},
                               {"Preview", "org.glacier.viewer", "Preview"},
                               {"System Preferences", "org.glacier.preferences", "PrefApp"},
                               {"Text Editor", "org.glacier.editor", "Edit"},
                               {"Time Machine", "org.glacier.backup", "Time Machine"},
                               {"Utilities", "", "UtilitiesFolder"},
                               {"Activity Monitor", "org.glacier.monitor", "ActivityMonitor", true},
                               {"Disk Utility", "org.glacier.disks", "", true},
                               {"Gallery", "org.glacier.gallery", "", true},
                               {"Screenshot", "org.kde.spectacle", "", true},
                               {"Terminal", "org.kde.konsole", "Terminal", true}};
    QList<Entry> result;
    for (auto &item : catalog)
        if (item.utility == utilities && (item.id.isEmpty() || KService::serviceByDesktopName(item.id)))
            result << item;
    return result;
}
// Only callers holding a catalog entry can launch an application here.
inline void launch(const Entry &entry) {
    if (entry.id.isEmpty()) {
        QProcess::startDetached(QDir::homePath() + "/.local/bin/glacier-core",
                                {"files", "finder:Utilities"});
    } else if (auto service = KService::serviceByDesktopName(entry.id)) {
        auto job = new KIO::ApplicationLauncherJob(service);
        job->start();
    }
}
} // namespace Glacier::Catalog

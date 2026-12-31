#pragma once
#include <QtWidgets>

namespace Glacier::Finder {
inline QIcon art(QString name, QString fallback = "folder") {
    auto path = QDir::homePath() + "/.local/share/glacier-private/icons/" + name +
                (name.endsWith(".svg") ? "" : ".png");
    return QFileInfo::exists(path) ? QIcon(path) : QIcon::fromTheme(fallback);
}

class FileIcons final : public QFileIconProvider {
  public:
    QIcon icon(const QFileInfo &f) const override {
        if (f.isSymLink())
            return QFileIconProvider::icon(f);
        if (f.absoluteFilePath() == QDir::homePath() + "/Desktop/GlacierHD.desktop")
            return art("GlacierHD.svg", "drive-harddisk");
        if (f.absoluteFilePath() == QDir::homePath() + "/Desktop/TimeMachine.desktop")
            return art("GenericTimeMachineDiskIcon", "glacier-backup");
        if (f.isDir()) {
            if (f.isRoot())
                return art("GlacierHD.svg", "drive-harddisk");
            if (f.absoluteFilePath() == QDir::homePath())
                return art("HomeFolderIcon", "user-home");
            static const QHash<QString, QString> dirs{
                {"Desktop", "DesktopFolderIcon"},     {"Downloads", "DownloadsFolder"},
                {"Documents", "DocumentsFolderIcon"}, {"Applications", "ApplicationsFolderIcon"},
                {"Music", "MusicFolderIcon"},         {"Movies", "MovieFolderIcon"},
                {"Videos", "MovieFolderIcon"},        {"Pictures", "PicturesFolderIcon"},
                {"Sites", "SitesFolderIcon"},         {"Library", "LibraryFolderIcon"},
                {"Public", "PublicFolderIcon"},       {"System", "SystemFolderIcon"},
                {"Users", "UsersFolderIcon"},         {"Utilities", "UtilitiesFolder"},
                {"GlacierOS", "DeveloperFolderIcon"}};
            return art(dirs.value(f.fileName(), "GenericFolderIcon"));
        }
        static const QHash<QString, QString> types{{"pdf", "pdf"},
                                                   {"jpg", "jpeg"},
                                                   {"jpeg", "jpeg"},
                                                   {"png", "png"},
                                                   {"mp3", "iTunes-mp3"},
                                                   {"mov", "Movie"},
                                                   {"txt", "GenericDocumentIcon"}};
        auto id = types.value(f.suffix().toLower());
        return id.isEmpty() ? QFileIconProvider::icon(f) : art(id, "text-x-generic");
    }
};

// Draw each piece on integer pixel boundaries. Adjacent buttons share one seam.
class Segment final : public QToolButton {
    int glyph;

  public:
    Segment(QAction *action, int symbol, QWidget *parent) : QToolButton(parent), glyph(symbol) {
        setDefaultAction(action);
        setAccessibleName(action->text());
        setToolTip(action->text());
        setFixedSize(glyph == 6 ? 40 : glyph < 2 ? 27 : 28, 22);
        setFocusPolicy(Qt::StrongFocus);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        bool left = glyph == 0 || glyph == 2 || glyph == 6, right = glyph == 1 || glyph == 5 || glyph == 6;
        bool down = isChecked() || isDown();
        QLinearGradient g(0, 0, 0, 22);
        g.setColorAt(0, down ? "#383838" : "#fff");
        g.setColorAt(.24, down ? "#575757" : "#f7f7f7");
        g.setColorAt(1, down ? "#757575" : "#bdbdbd");
        p.setRenderHint(QPainter::Antialiasing);
        p.setBrush(g);
        p.setPen(QColor(hasFocus() ? "#3683ca" : "#555555"));
        p.drawRoundedRect(QRectF(left ? .5 : -5, .5, width() + (left ? -.5 : 5) + (right ? -.5 : 5), 21), 3,
                          3);
        if (!right)
            p.drawLine(width() - 1, 1, width() - 1, height() - 2);
        QColor ink = !isEnabled() ? QColor("#929292") : down ? QColor("#ffffff") : QColor("#292929");
        p.translate(width() / 2, 11);
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        if (glyph < 2) {
            if (glyph == 0)
                p.scale(-1, 1);
            p.drawPolygon(QPolygonF{{-4, -5}, {5, 0}, {-4, 5}});
        } else if (glyph == 6) {
            p.drawPolygon(QPolygonF{{6, -2}, {14, -2}, {10, 2}});
            p.translate(-6, 0);
            for (int i = 0; i < 8; i++) {
                p.rotate(45);
                p.drawRect(QRectF(-1.4, -7, 2.8, 4));
            }
            p.drawEllipse(QPointF(0, 0), 5.4, 5.4);
            p.setBrush(QColor("#ebebeb"));
            p.drawEllipse(QPointF(), 2.5, 2.5);
        } else {
            p.setRenderHint(QPainter::Antialiasing, false);
            p.setPen(ink);
            p.setBrush(Qt::NoBrush);
            if (glyph == 2)
                for (int x : {-5, 1})
                    for (int y : {-5, 1})
                        p.drawRect(x, y, 3, 3);
            if (glyph == 3)
                for (int y : {-5, -2, 1, 4})
                    p.drawLine(-6, y, 5, y);
            if (glyph == 4) {
                p.drawRect(-6, -5, 12, 10);
                for (int x : {-2, 2})
                    p.drawLine(x, -5, x, 5);
            }
            if (glyph == 5) {
                p.fillRect(-3, -4, 7, 9, ink);
                for (int x : {-7, -5, 5, 7})
                    p.drawLine(x, -3, x, 3);
            }
        }
    }
};
class Header final : public QHeaderView {
  public:
    using QHeaderView::QHeaderView;
    void paintSection(QPainter *p, const QRect &r, int column) const override {
        p->save();
        bool sorted = sortIndicatorSection() == column;
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, sorted ? "#76b7ea" : "#fdfdfd");
        g.setColorAt(.57, sorted ? "#abd6ff" : "#e6e6e6");
        g.setColorAt(1, sorted ? "#e4f2ff" : "#ffffff");
        p->fillRect(r, g);
        p->setPen(QColor("#b3b3b3"));
        p->drawLine(r.topRight(), r.bottomRight());
        p->drawLine(r.bottomLeft(), r.bottomRight());
        auto f = font();
        f.setPixelSize(11);
        p->setFont(f);
        p->setPen(Qt::black);
        p->drawText(r.adjusted(column == 0 ? 29 : 9, 0, -14, 0), Qt::AlignVCenter,
                    model()->headerData(column, Qt::Horizontal).toString());
        if (sorted) {
            p->translate(r.right() - 8, r.center().y());
            if (sortIndicatorOrder() == Qt::DescendingOrder)
                p->rotate(180);
            p->setPen(Qt::NoPen);
            p->setBrush(QColor("#486780"));
            p->drawPolygon(QPolygon{{0, -3}, {-4, 3}, {4, 3}});
        }
        p->restore();
    }
};

class Sidebar final : public QStyledItemDelegate {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        p->save();
        auto r = o.rect;
        bool heading = i.data(Qt::UserRole).toString().isEmpty();
        bool selected = o.state & QStyle::State_Selected;
        auto font = o.font;
        font.setPixelSize(11);
        font.setBold(heading || selected);
        p->setFont(font);
        if (selected) {
            QLinearGradient band(r.topLeft(), r.bottomLeft());
            band.setColorAt(0, "#83b9ea");
            band.setColorAt(.47, "#4d94db");
            band.setColorAt(1, "#1660ad");
            p->fillRect(r, band);
        }
        if (heading) {
            p->setBrush(QColor("#9caab7"));
            p->setPen(Qt::NoPen);
            int y = r.center().y();
            if (i.data(Qt::UserRole + 1).toBool())
                p->drawPolygon(QPolygon{{9, y - 4}, {9, y + 4}, {15, y}});
            else
                p->drawPolygon(QPolygon{{8, y - 3}, {16, y - 3}, {12, y + 4}});
        } else
            i.data(Qt::DecorationRole).value<QIcon>().paint(p, 23, r.center().y() - 7, 16, 16);
        r.adjust(heading ? 20 : 43, 0, -5, 0);
        auto label = p->fontMetrics().elidedText(i.data().toString(), Qt::ElideRight, r.width());
        if (heading || selected) {
            p->setPen(selected ? QColor("#315a8c") : QColor("#ffffff"));
            p->drawText(r.translated(0, 1), Qt::AlignVCenter, label);
        }
        p->setPen(heading ? QColor("#718499") : selected ? QColor("#ffffff") : QColor("#121212"));
        p->drawText(r, Qt::AlignVCenter, label);
        p->restore();
    }
};

class Grid final : public QStyledItemDelegate {
    mutable QCache<QString, QPixmap> previews{64};

  public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        p->save();
        auto rect = o.rect;
        int side = o.decorationSize.width();
        bool selected = o.state & QStyle::State_Selected;
        QRect iconRect(rect.center().x() - side / 2, rect.top() + 8, side, side);
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        if (selected) {
            p->setBrush(QColor("#d2d2d2"));
            p->drawRoundedRect(iconRect.adjusted(-4, -4, 4, 4), 7, 7);
        }
        QString file = i.data(QFileSystemModel::FilePathRole).toString();
        QPixmap thumb;
        if (!file.isEmpty() &&
            QRegularExpression("\\.(png|jpe?g|webp|bmp|gif)$", QRegularExpression::CaseInsensitiveOption)
                .match(file)
                .hasMatch()) {
            QFileInfo f(file);
            QString key = file + QString::number(f.lastModified().toMSecsSinceEpoch());
            if (auto hit = previews.object(key))
                thumb = *hit;
            else if (f.isFile() && f.size() < 64000000) {
                QImageReader reader(file);
                auto size = reader.size();
                if (size.isValid() && qint64(size.width()) * size.height() < 50000000) {
                    reader.setScaledSize(size.scaled(256, 256, Qt::KeepAspectRatio));
                    reader.setAutoTransform(true);
                    thumb = QPixmap::fromImage(reader.read());
                }
                previews.insert(key, new QPixmap(thumb));
            }
        }
        if (thumb.isNull())
            i.data(Qt::DecorationRole).value<QIcon>().paint(p, iconRect);
        else {
            QRect box(QPoint(), thumb.size().scaled(side - 8, side - 8, Qt::KeepAspectRatio));
            box.moveCenter(iconRect.center());
            p->fillRect(box.adjusted(-4, -2, 4, 5), QColor(0, 0, 0, 55));
            p->fillRect(box.adjusted(-3, -3, 3, 3), Qt::white);
            p->setRenderHint(QPainter::SmoothPixmapTransform);
            p->drawPixmap(box, thumb);
        }
        auto font = o.font;
        font.setPixelSize(12);
        p->setFont(font);
        auto label = p->fontMetrics().elidedText(i.data().toString(), Qt::ElideMiddle, rect.width() - 14);
        QRect tag(0, 0, p->fontMetrics().horizontalAdvance(label) + 12, 17);
        tag.moveCenter({rect.center().x(), iconRect.bottom() + 15});
        if (selected) {
            p->setBrush(QColor("#3876d8"));
            p->drawRoundedRect(tag, 8, 8);
        }
        p->setPen(selected ? Qt::white : Qt::black);
        p->drawText(tag, Qt::AlignCenter, label);
        p->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &) const override {
        int n = o.decorationSize.width();
        return {qMax(100, n + 49), n + 48};
    }
};
} // namespace Glacier::Finder

#include <QApplication>
#include <QKeyEvent>
#include <QProcess>
#include <QDir>
#include <QWidget>
#include <KFileItem>

// Listen only to Dolphin file views. Do not read or change the system clipboard.
class PreviewKey final : public QObject {
    Q_OBJECT
    QHash<QObject*,QString> choices;
public:
    explicit PreviewKey(QObject *app):QObject(app) { app->installEventFilter(this); }
    bool eventFilter(QObject *obj,QEvent *event) override {
        if(event->type()==QEvent::Show && obj->inherits("DolphinView") && !choices.contains(obj)) {
            if(connect(obj,SIGNAL(selectionChanged(KFileItemList)),this,SLOT(selected(KFileItemList)))) {
                choices.insert(obj,{});
                connect(obj,&QObject::destroyed,this,[this,obj]{choices.remove(obj);});
            }
        }
        if(event->type()!=QEvent::KeyPress && event->type()!=QEvent::ShortcutOverride) return false;
        auto key=static_cast<QKeyEvent*>(event);
        if(key->key()!=Qt::Key_Space || key->modifiers()!=Qt::NoModifier) return false;
        auto widget=qobject_cast<QWidget*>(obj);
        for(auto w=widget;w;w=w->parentWidget()) {
            if(w->inherits("QLineEdit") || w->inherits("QTextEdit") || w->inherits("QPlainTextEdit")) return false;
            const auto file=choices.value(w);
            if(file.isEmpty()) continue;
            if(event->type()==QEvent::ShortcutOverride) {event->accept();return true;}
            if(key->isAutoRepeat()) return true;
            return QProcess::startDetached(QDir::homePath()+"/.local/bin/glacier-preview",{file});
        }
        return false;
    }
private slots:
    void selected(const KFileItemList &items) {
        choices[sender()]=items.size()==1 && items.first().isLocalFile() ? items.first().url().toLocalFile() : QString();
    }
};

void installDolphinPreview() {
    if(qApp && QCoreApplication::applicationFilePath()=="/usr/bin/dolphin") {
        static auto filter=new PreviewKey(qApp);
        (void)filter;
    }
}
#include "dolphin.moc"

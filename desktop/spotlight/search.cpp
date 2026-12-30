#include "../widgets.h"
#include "../math.h"
#include <QtWidgets>
#include <QtConcurrent>
#include <KService>
#include <KIO/ApplicationLauncherJob>

namespace {
struct Hit {
    QString name,kind,path;
    KService::Ptr app;
};
QList<Hit> catalog() {
    QList<Hit> list;
    for(auto app: KService::allServices()) {
        const bool setting=app->desktopEntryName().startsWith("kcm_");
        if(setting || (app->isApplication() && !app->noDisplay()))
            list.append({app->name(),setting?"System Settings":"Applications",app->entryPath(),app});
    }
    return list;
}
QList<Hit> localFiles() {
    QList<Hit> items;
    QDirIterator it(QDir::homePath(),QDir::Files|QDir::Dirs|QDir::NoDotAndDotDot|QDir::NoSymLinks,QDirIterator::Subdirectories);
    while(it.hasNext() && items.size()<30000) {
        it.next();
        if(it.filePath().startsWith(QDir::homePath()+"/GlacierOS/build/")) continue;
        items.append({it.fileName(),it.fileInfo().isDir()?"Folders":"Documents",it.filePath(),{}});
    }
    return items;
}
void preview(QString path) {
    QProcess::startDetached(QDir::homePath()+"/.local/bin/glacier-preview",{path});
}
void openFile(const QString &path) {
    // Do not execute files from search or a stack.
    QFileInfo f(path);
    if(f.isDir()) {
        const auto core=QDir::homePath()+"/.local/bin/glacier-core";
        if(QFileInfo(core).isExecutable()) QProcess::startDetached(core,{"files",path});
        else QProcess::startDetached("/usr/bin/dolphin",{path});
    }
    else preview(path);
}
class Finder final : public QFrame {
    QLineEdit *field=new QLineEdit;
    QListWidget *list=new QListWidget;
    QLabel *hint=new QLabel;
    QList<Hit> apps=catalog(),files,results;
    bool searching=true;
    void refresh() {
        list->clear();results.clear();
        const QString text=field->text().trimmed();
        auto add=[this](Hit h) {
            auto icon=h.app?QIcon::fromTheme(h.app->icon()):QIcon::fromTheme(h.kind=="Calculator"?"accessories-calculator":h.kind=="Folders"?"folder":"text-x-generic");
            auto item=new QListWidgetItem(icon,h.name,list);
            item->setSizeHint(QSize(370,26));
            item->setToolTip(h.path.toHtmlEscaped());
            results.append(h);
        };
        if(!text.isEmpty()) {
            if(auto n=Arithmetic::evaluate(text);n && *n!=text) add({"= "+*n,"Calculator",*n,{}});
            const auto key=text.toCaseFolded();
            for(int pass=0;pass<3;++pass) {
                for(auto source:{&apps,&files}) {
                    for(auto &h:*source) {
                        if(results.size()>=80) break;
                        const auto name=h.name.toCaseFolded();
                        int rank=name==key?0:name.startsWith(key)?1:name.contains(key)?2:3;
                        if(rank==pass) add(h);
                    }
                }
            }
        }
        if(list->count()) list->setCurrentRow(0);
        else hint->setText(text.isEmpty()?"Applications, settings, files and calculations":searching?"Searching local files…":"No local matches");
        list->setVisible(list->count()>0);
        list->setFixedHeight(qMin(12,list->count())*26+2);
        adjustSize();
    }
    void open(bool look=false) {
        int i=list->currentRow();
        if(i<0 || i>=results.size()) return;
        auto h=results[i];
        if(h.app && look) return;
        if(h.kind=="Calculator") {field->setText(h.path);field->selectAll();return;}
        window()->hide();
        if(h.app) (new KIO::ApplicationLauncherJob(h.app))->start();
        else if(look) preview(h.path);
        else openFile(h.path);
    }
    bool eventFilter(QObject *obj,QEvent *e) override {
        if(e->type()==QEvent::KeyPress) {
            auto k=static_cast<QKeyEvent*>(e);
            if(obj==list && (k->key()==Qt::Key_Return || k->key()==Qt::Key_Enter)) {open();return true;}
            if(k->key()==Qt::Key_Up || k->key()==Qt::Key_Down) {
                int dir=k->key()==Qt::Key_Up?-1:1;
                if(list->count()) list->setCurrentRow(qBound(0,list->currentRow()+dir,list->count()-1));
                return true;
            }
            if(k->key()==Qt::Key_Space && (obj==list || k->modifiers()==Qt::ControlModifier)) {open(true);return true;}
        }
        return QFrame::eventFilter(obj,e);
    }
public:
    Finder(QWidget *overlay,QString query):QFrame(overlay) {
        setFixedWidth(qMin(452,overlay->width()-20));setObjectName("search");
        setStyleSheet("#search{background:#f4f4f4;border:1px solid #566478;border-bottom-left-radius:7px;border-bottom-right-radius:7px;}"
                      "#band{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #5e95eb,stop:1 #1556ba);}"
                      "#brand{font-weight:bold;color:white;font-size:15px;} QListWidget{background:#fff;border:0px;}");
        auto v=new QVBoxLayout(this);v->setSpacing(0);v->setContentsMargins(1,1,1,5);
        auto band=new QFrame;band->setObjectName("band");auto h=new QHBoxLayout(band);
        h->setContentsMargins(12,6,8,6);
        auto label=new QLabel("Search");label->setObjectName("brand");h->addWidget(label);
        field->setClearButtonEnabled(true);field->setAccessibleName("Search local files and applications");
        field->setProperty("search",true);field->setTextMargins(6,0,5,0);h->addWidget(field);
        v->addWidget(band);v->addWidget(list);v->addWidget(hint);hint->setMargin(6);
        hint->setTextFormat(Qt::PlainText);hint->setFixedWidth(width()-4);
        field->installEventFilter(this);list->installEventFilter(this);
        connect(field,&QLineEdit::textChanged,this,[this]{refresh();});
        connect(field,&QLineEdit::returnPressed,this,[this]{open();});
        connect(list,&QListWidget::itemClicked,this,[this]{open();});
        connect(list,&QListWidget::currentRowChanged,this,[this](int i){
            if(i>=0 && i<results.size()) {
                auto hit=results[i];
                QString path=hit.app?QString():hit.path;
                hint->setText(hint->fontMetrics().elidedText(hit.kind+"   "+path,Qt::ElideMiddle,width()-22));
            }
        });
        auto watcher=new QFutureWatcher<QList<Hit>>(this);
        connect(watcher,&QFutureWatcherBase::finished,this,[this,watcher]{files=watcher->result();searching=false;refresh();});
        watcher->setFuture(QtConcurrent::run(localFiles));
        field->setText(query);refresh();
        move(overlay->width()-width()-10,24);
        QTimer::singleShot(0,field,[this]{field->setFocus();});
    }
};
}
QWidget *createSearch(QWidget *overlay,const QString &query) { return new Finder(overlay,query); }

QWidget *createStack(QWidget *overlay) {
    auto frame=new QFrame(overlay);frame->setObjectName("stack");
    frame->setStyleSheet("#stack{border:1px solid #949aa6;border-radius:14px;background:rgba(20,25,33,235);} QLabel,QListWidget {color:white;background:transparent;border:none;}");
    auto v=new QVBoxLayout(frame);v->setContentsMargins(15,12,15,14);
    auto title=new QLabel("<b>Downloads</b>");title->setAlignment(Qt::AlignCenter);v->addWidget(title);
    const auto path=QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    auto list=new QListWidget;list->setViewMode(QListView::IconMode);
    list->setMovement(QListView::Static);list->setIconSize(QSize(48,48));list->setGridSize(QSize(109,84));
    QFileIconProvider icons;
    for(auto &file:QDir(path).entryInfoList(QDir::Dirs|QDir::Files|QDir::NoDotAndDotDot|QDir::NoSymLinks,QDir::Time)) {
        auto entry=new QListWidgetItem(icons.icon(file),file.fileName(),list);
        entry->setData(Qt::UserRole,file.filePath());
        if(list->count()==60) break;
    }
    QObject::connect(list,&QListWidget::itemClicked,overlay,[overlay](auto item){auto path=item->data(Qt::UserRole).toString();overlay->hide();openFile(path);});
    if(list->count()) v->addWidget(list);
    else { auto empty=new QLabel("No downloads"); empty->setAlignment(Qt::AlignCenter);v->addWidget(empty);list->deleteLater(); }
    auto button=new QPushButton("Open Downloads");v->addWidget(button,0,Qt::AlignCenter);
    QObject::connect(button,&QPushButton::clicked,overlay,[overlay,path]{overlay->hide();openFile(path);});
    frame->resize(490,100+qBound(1,(list->count()+3)/4,3)*86);
    frame->move(qMin(overlay->width()/2-100,overlay->width()-frame->width()-8),overlay->height()-frame->height()-84);
    return frame;
}

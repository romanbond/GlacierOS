#include "aqua.h"
#include <QtWidgets>

namespace {
QIcon art(const QString &name) {
    return QIcon(":/icons/"+name+".svg");
}

class Chrome final : public QWidget {
    bool footer;
public:
    explicit Chrome(bool bottom=false):footer(bottom) {}
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); Aqua::metal(&p,rect(),footer);
        if(footer) { p.setPen(QColor("#999999")); p.drawLine(0,0,width(),0); }
    }
};

class Tool final : public QToolButton {
public:
    Tool(const QString &text,const QString &icon) {
        setText(text); setIcon(art(icon)); setCheckable(true);
        setFixedSize(84,61); setFocusPolicy(Qt::StrongFocus); setToolTip(text);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        if(isChecked()||underMouse()||isDown()) {
            QLinearGradient shade(0,0,0,height());
            shade.setColorAt(0,QColor(0,0,0,isChecked()?80:24));
            shade.setColorAt(1,QColor(0,0,0,isChecked()?28:6));
            p.fillRect(rect(),shade); p.setPen(QColor(0,0,0,45));
            p.drawLine(0,0,0,height());p.drawLine(width()-1,0,width()-1,height());
        }
        if(hasFocus()) { p.setPen(QColor("#2670bb"));p.drawRect(rect().adjusted(1,1,-2,-2)); }
        icon().paint(&p,QRect((width()-36)/2,4,36,36));
        auto r=rect().adjusted(0,38,0,0);
        p.setPen(QColor(255,255,255,138));p.drawText(r.translated(0,1),Qt::AlignCenter,text());
        p.setPen(Qt::black);p.drawText(r,Qt::AlignCenter,text());
    }
};

QWidget *segments(QStringList names,QButtonGroup **out=nullptr) {
    auto w=new QWidget; auto h=new QHBoxLayout(w);
    h->setSpacing(0); h->setContentsMargins(0,0,0,0);
    auto group=new QButtonGroup(w);
    for(int i=0;i<names.size();++i) {
        auto b=new QToolButton;
        b->setText(names[i]); b->setProperty("segment",true); b->setCheckable(true);
        b->setFocusPolicy(Qt::StrongFocus);
        b->setFixedSize(qMax(70,b->fontMetrics().horizontalAdvance(names[i])+24),23);
        h->addWidget(b);group->addButton(b,i);
    }
    group->button(0)->setChecked(true);
    if(out) *out=group;
    return w;
}
QFrame *line(){
    auto bar=new QFrame; bar->setFrameShape(QFrame::HLine);
    bar->setFrameShadow(QFrame::Sunken);return bar;
}
QLabel *heading(const QString &title) {
    auto label=new QLabel(title); auto f=label->font(); f.setBold(true);
    label->setFont(f);return label;
}
QHBoxLayout *row(std::initializer_list<QWidget*> controls) {
    auto h=new QHBoxLayout;
    h->setSpacing(7);
    for(auto w:controls) h->addWidget(w);
    h->addStretch(); return h;
}
QProgressBar *meter(int value) {
    auto m=new QProgressBar; m->setTextVisible(false); m->setFixedHeight(17);
    if(value<0) m->setRange(0,0);else m->setValue(value);
    return m;
}
QListWidget *places() {
    auto list=new QListWidget;
    list->setObjectName("Places");
    list->setAccessibleName("Places"); list->setIconSize(QSize(20,20));
    auto palette=list->palette();
    palette.setColor(QPalette::Base,QColor("#d9e2ed"));
    palette.setColor(QPalette::Inactive,QPalette::HighlightedText,Qt::white);
    list->setPalette(palette);
    for(auto name:{"Desktop","Documents","Downloads","Pictures","Music","Movies","Projects","Shared","Archives","Backups","Public","Templates"}) {
        auto item=new QListWidgetItem(art("folder"),name,list);
        item->setSizeHint(QSize(150,25));
    }
    list->setCurrentRow(1);return list;
}

class Gallery final : public QMainWindow {
    Aqua *style;
    QStackedWidget *pages=new QStackedWidget;
    QButtonGroup *tools=new QButtonGroup(this);
    QLabel *status=new QLabel("Ready");
    QCheckBox *reduce=new QCheckBox("Reduce motion");
    QLineEdit *search=new QLineEdit;
    QStringList names={"Controls","Text & Lists","Progress","Windows","Artwork"};
    QStringList keywords={"buttons checkboxes radio slider tabs segmented controls",
        "search password text fields list sidebar scrollbar selection",
        "progress bar indeterminate animation pause",
        "dialog menu context toolbar status frame resize",
        "icons cursor folder assets sizes"};
    int sequence=0;
    void select(int i) {
        pages->setCurrentIndex(i); tools->button(i)->setChecked(true);
        status->setText(names[i]+"   •   "+QString::number(i+1)+" of 5");
    }
    QVBoxLayout *page() {
        auto w=new QWidget; pages->addWidget(w);
        auto v=new QVBoxLayout(w);v->setContentsMargins(24,17,24,17);v->setSpacing(10);
        return v;
    }
    void sheet() {
        auto dialog=new QDialog(this); dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->setWindowTitle("Save Changes");dialog->setWindowModality(Qt::WindowModal);
        auto grid=new QGridLayout(dialog); grid->setContentsMargins(20,18,20,16);
        auto icon=new QLabel;icon->setPixmap(art("glacier-gallery").pixmap(56,56));
        grid->addWidget(icon,0,0,2,1);
        grid->addWidget(heading("Save changes to the sample document?"),0,1);
        grid->addWidget(new QLabel("This example does not write a file."),1,1);
        auto buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
        grid->addWidget(buttons,2,1);
        connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
        connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
        connect(dialog,&QDialog::finished,this,[this](int code){status->setText(code?"Save selected":"Canceled");});
        dialog->open();
    }
    void controls() {
        auto v=page();
        auto cols=new QHBoxLayout;cols->setSpacing(32);
        auto a=new QVBoxLayout; auto b=new QVBoxLayout;
        cols->addLayout(a,1); cols->addLayout(b,1);
        auto controlsBox=new QWidget; controlsBox->setLayout(cols);
        cols->setContentsMargins(0,0,0,0);controlsBox->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);v->addWidget(controlsBox);
        a->setSpacing(9); b->setSpacing(9);
        auto apply=new QPushButton("Apply");apply->setDefault(true);
        auto cancel=new QPushButton("Cancel");
        auto inactive=new QPushButton("Disabled");inactive->setEnabled(false);
        connect(apply,&QPushButton::clicked,this,[this]{status->setText("Applied the sample settings");});
        connect(cancel,&QPushButton::clicked,this,[this]{status->setText("Canceled the sample changes");});
        a->addWidget(heading("Push buttons"));
        a->addLayout(row({apply,cancel,inactive}));
        a->addSpacing(4);a->addWidget(heading("Checkboxes"));
        auto check=new QCheckBox("Show preview");check->setChecked(true);
        auto mixed=new QCheckBox("Mixed");mixed->setCheckState(Qt::PartiallyChecked);
        auto off=new QCheckBox("Hidden");
        a->addLayout(row({check,mixed,off}));
        b->addWidget(heading("Segmented control"));
        QButtonGroup *views;
        b->addWidget(segments({"Icons","List","Columns"},&views),0,Qt::AlignLeft);
        connect(views,&QButtonGroup::idClicked,this,[this,views](int i){status->setText(views->button(i)->text()+" view");});
        b->addSpacing(4);b->addWidget(heading("Radio buttons"));
        auto small=new QRadioButton("Small"); auto medium=new QRadioButton("Medium"); auto large=new QRadioButton("Large");
        medium->setChecked(true);
        b->addLayout(row({small,medium,large}));
        v->addWidget(line());
        auto lower=new QHBoxLayout; lower->setSpacing(20);
        auto sidebar=places(); sidebar->setFixedWidth(188);
        lower->addWidget(sidebar);
        auto tabs=new QTabWidget;
        auto tab=new QWidget;auto grid=new QGridLayout(tab);
        grid->setContentsMargins(16,12,16,12);grid->setHorizontalSpacing(12);grid->setVerticalSpacing(7);
        auto name=new QLineEdit("Documents");
        auto slider=new QSlider(Qt::Horizontal);slider->setRange(0,100);slider->setValue(65);
        auto percent=new QLabel("65%"); percent->setMinimumWidth(40);
        auto progress=meter(65);auto busy=meter(-1);
        grid->addWidget(new QLabel("Name:"),0,0,Qt::AlignRight);
        grid->addWidget(name,0,1,1,2);
        grid->addWidget(new QLabel("Amount:"),1,0,Qt::AlignRight);
        grid->addWidget(slider,1,1);grid->addWidget(percent,1,2);
        grid->addWidget(new QLabel("Progress:"),2,0,Qt::AlignRight);
        grid->addWidget(progress,2,1,1,2);
        grid->addWidget(new QLabel("Working:"),3,0,Qt::AlignRight);
        grid->addWidget(busy,3,1,1,2);
        connect(slider,&QSlider::valueChanged,progress,&QProgressBar::setValue);
        connect(slider,&QSlider::valueChanged,this,[percent](int n){percent->setText(QString::number(n)+"%");});
        connect(sidebar,&QListWidget::currentTextChanged,name,&QLineEdit::setText);
        connect(check,&QCheckBox::toggled,tab,&QWidget::setEnabled);
        tabs->addTab(tab,"General");
        auto text=new QTextEdit("Use Tab to move between controls. Use the arrow keys to adjust a slider or a selection.");
        tabs->addTab(text,"Notes");
        auto access=new QWidget;auto form=new QFormLayout(access);
        auto role=new QComboBox; role->addItems({"Read & Write","Read only","No access"});
        form->addRow("Owner:",new QLabel("glacier"));form->addRow("Privileges:",role);
        tabs->addTab(access,"Sharing");
        lower->addWidget(tabs,1);v->addLayout(lower,1);
        v->setStretch(0,0); a->setSizeConstraint(QLayout::SetMinimumSize);
    }
    void inputs() {
        auto v=page();auto form=new QFormLayout;
        auto field=new QLineEdit;field->setPlaceholderText("Filter the file list");form->addRow("Filter:",field);
        auto pass=new QLineEdit;pass->setEchoMode(QLineEdit::Password);pass->setPlaceholderText("Sample text only");
        form->addRow("Secure field:",pass);
        auto combo=new QComboBox;combo->addItems({"Name","Kind","Date modified"});form->addRow("Sort by:",combo);
        v->addLayout(form);v->addWidget(line());
        auto split=new QSplitter;auto list=places();split->addWidget(list);
        auto table=new QTreeWidget; table->setHeaderLabels({"Name","Kind","Size"});
        table->setAlternatingRowColors(true);table->setRootIsDecorated(false);
        table->setColumnWidth(0,210);table->setColumnWidth(1,130);
        auto filter=[table,field]{
            for(int j=0;j<table->topLevelItemCount();++j) {
                auto entry=table->topLevelItem(j);
                entry->setHidden(!entry->text(0).contains(field->text(),Qt::CaseInsensitive));
            }
        };
        auto populate=[=]{
            table->clear(); QString folder=list->currentItem()->text();
            for(int i=1;i<=32;i++){
                auto item=new QTreeWidgetItem(table,{folder+" "+QString::number(i),"Folder",QDate(2026,1,1).addDays(32-i).toString(Qt::ISODate)});
                item->setIcon(0,art("folder"));
            }
            filter();
        };
        connect(list,&QListWidget::currentRowChanged,table,populate);
        connect(combo,&QComboBox::currentIndexChanged,table,[table](int i){table->sortItems(i,Qt::AscendingOrder);});
        table->headerItem()->setText(2,"Date modified");
        connect(field,&QLineEdit::textChanged,table,filter);
        populate();split->addWidget(table);split->setSizes({170,510});v->addWidget(split,1);
    }
    void feedback() {
        auto v=page();v->addStretch();
        v->addWidget(heading("Copying files"));
        auto bar=meter(35);v->addWidget(bar);
        auto value=new QSlider(Qt::Horizontal);value->setRange(0,100);value->setValue(35);
        auto number=new QLabel("35%"); number->setFixedWidth(48);
        auto h=new QHBoxLayout; h->addWidget(value);h->addWidget(number);v->addLayout(h);
        connect(value,&QSlider::valueChanged,bar,&QProgressBar::setValue);
        connect(value,&QSlider::valueChanged,this,[number](int n){number->setText(QString::number(n)+"%");});
        v->addWidget(line());v->addWidget(heading("Preparing to copy…")); v->addWidget(meter(-1));
        auto pause=new QPushButton("Pause");v->addWidget(pause,0,Qt::AlignRight);
        connect(pause,&QPushButton::clicked,reduce,&QCheckBox::toggle);
        connect(reduce,&QCheckBox::toggled,pause,[pause](bool stop){pause->setText(stop?"Resume":"Pause");});
        v->addStretch();
    }
    void windows() {
        auto v=page();v->addWidget(heading("Windows and menus"));
        auto toolbar=new QToolBar;toolbar->setIconSize(QSize(24,24));
        auto editor=new QTextEdit("Select text and open the context menu.\nResize the window to inspect the controls.");
        toolbar->addAction(art("fields"),"Select all",editor,&QTextEdit::selectAll);
        toolbar->addAction(art("windows"),"Open dialog",this,&Gallery::sheet);
        v->addWidget(toolbar);v->addWidget(editor);
        auto dialog=new QPushButton("Open Dialog…");dialog->setDefault(true);
        connect(dialog,&QPushButton::clicked,this,&Gallery::sheet);
        auto menuButton=new QPushButton("View");
        auto menu=new QMenu(menuButton);
        for(int i=0;i<names.size();++i) menu->addAction(names[i],this,[this,i]{select(i);});
        menuButton->setMenu(menu);
        v->addLayout(row({dialog,menuButton}));
    }
    void artwork() {
        auto v=page(); auto g=new QGridLayout;v->addLayout(g);
        int i=0;
        for(auto icon:{"glacier-gallery","controls","fields","progress","windows","folder","utilities-terminal","preferences-system"}) {
            auto sample=new QWidget; auto l=new QVBoxLayout(sample);
            auto icons=new QHBoxLayout;
            for(int size:{16,32,56}) {
                auto lab=new QLabel;lab->setPixmap(art(icon).pixmap(size,size));icons->addWidget(lab,0,Qt::AlignBottom);
            }
            l->addLayout(icons);
            l->addWidget(new QLabel(icon),0,Qt::AlignCenter);
            g->addWidget(sample,i/4,i%4);++i;
        }
        v->addWidget(line());v->addWidget(heading("Cursors"));
        auto h=new QHBoxLayout;
        for(auto pair: {qMakePair("Arrow",Qt::ArrowCursor),qMakePair("Link",Qt::PointingHandCursor),
                        qMakePair("Text",Qt::IBeamCursor),qMakePair("Resize",Qt::SizeHorCursor),qMakePair("Wait",Qt::WaitCursor)}) {
            auto lab=new QLabel(pair.first);lab->setCursor(pair.second);lab->setAlignment(Qt::AlignCenter);
            lab->setFrameStyle(QFrame::StyledPanel|QFrame::Sunken);lab->setMinimumHeight(40);h->addWidget(lab);
        }
        v->addLayout(h);
    }
public:
    explicit Gallery(Aqua *theme):style(theme) {
        setWindowTitle("Component Gallery");setWindowIcon(art("glacier-gallery"));
        auto window=new QWidget;auto layout=new QVBoxLayout(window);
        layout->setContentsMargins(0,0,0,0);layout->setSpacing(0);
        auto file=menuBar()->addMenu("&File");file->addAction("Open Dialog…",QKeySequence::Open,this,&Gallery::sheet);
        file->addSeparator();file->addAction("Close",QKeySequence::Close,this,&QWidget::close);
        auto view=menuBar()->addMenu("&View");
        auto top=new Chrome;auto h=new QHBoxLayout(top);
        h->setContentsMargins(10,0,14,0);h->setSpacing(0);
        QStringList ids={"controls","fields","progress","windows","glacier-gallery"};
        for(int i=0;i<names.size();++i) {
            auto t=new Tool(names[i],ids[i]);tools->addButton(t,i);h->addWidget(t);
            view->addAction(names[i],QKeySequence("Ctrl+"+QString::number(i+1)),this,[this,i]{select(i);});
        }
        h->addStretch();
        search->setProperty("search",true);search->setPlaceholderText("Search controls");
        search->setFixedWidth(186);search->setTextMargins(5,0,5,0); search->setClearButtonEnabled(true);
        search->addAction(QIcon::fromTheme("edit-find"),QLineEdit::LeadingPosition);
        h->addWidget(search); layout->addWidget(top);
        connect(tools,&QButtonGroup::idClicked,this,&Gallery::select);
        connect(search,&QLineEdit::textChanged,this,[this](QString s){
            if(s.isEmpty()){select(pages->currentIndex());return;}
            for(int i=0;i<names.size();++i)
                if((keywords[i]+" "+names[i]).contains(s,Qt::CaseInsensitive)){select(i);return;}
            status->setText("No matching controls");
        });
        view->addAction("Find",QKeySequence::Find,search,[this]{search->setFocus();search->selectAll();});
        controls();inputs();feedback();windows();artwork();
        layout->addWidget(pages,1);
        auto bottom=new Chrome(true);auto foot=new QHBoxLayout(bottom);foot->setContentsMargins(12,6,12,6);
        foot->addWidget(status);foot->addStretch();foot->addWidget(reduce);foot->addSpacing(12);
        auto contrast=new QCheckBox("High contrast");
        foot->addWidget(contrast);foot->addSpacing(10);
        connect(contrast,&QCheckBox::toggled,this,[this](bool on) {
            if(on) pages->setStyleSheet("QWidget {color:black;background:white;} QAbstractButton, QLineEdit, QComboBox, QTabBar::tab {border:1px solid black;padding:2px;} QAbstractButton:checked,QTabBar::tab:selected {color:white;background:black;} QWidget:focus {outline:2px solid #063d90;} QWidget:disabled {color:#545454;}");
            else pages->setStyleSheet("");
        });
        auto disable=new QCheckBox("Disabled");foot->addWidget(disable);foot->addSpacing(12);
        QButtonGroup *palette;foot->addWidget(segments({"Aqua","Graphite"},&palette));
        connect(palette,&QButtonGroup::idClicked,this,[this](int i){style->setGraphite(i);});
        connect(disable,&QCheckBox::toggled,pages,&QWidget::setDisabled);
        connect(reduce,&QCheckBox::toggled,this,[this](bool b){
            for(auto bar:findChildren<QProgressBar*>()) {bar->setProperty("paused",b);bar->update();}
        });
        layout->addWidget(bottom);
        setCentralWidget(window);select(0);resize(790,490);
        if(qApp->arguments().contains("--inspect")) {
            auto output=qApp->arguments().last();QDir().mkpath(output);
            auto timer=new QTimer(this);
            connect(timer,&QTimer::timeout,this,[=,this]{
                if(sequence==13){qApp->quit();return;}
                int i=sequence%5;
                if(sequence==5) palette->button(1)->click();
                if(sequence>=10) {
                    i=0;
                    disable->setChecked(sequence==10);
                    contrast->setChecked(sequence==11);
                    reduce->setChecked(true);
                }
                tools->button(i)->click();
                QTimer::singleShot(100,this,[=,this]{
                    if(!grab().save(output+"/"+QString::number(sequence)+".png")) qApp->exit(1);
                    ++sequence;
                });
            });timer->start(320);
        }
    }
};
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setApplicationDisplayName("Glacier");
    app.setDesktopFileName("org.glacier.gallery");
    auto theme=new Aqua;app.setStyle(theme);app.setPalette(theme->standardPalette());
    QFont font("Noto Sans");font.setPixelSize(13);app.setFont(font);
    Gallery gallery(theme);gallery.show();return app.exec();
}

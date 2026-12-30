#include <QtWidgets>
#include <QPdfDocument>
#include <QPdfView>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoWidget>
#include <KZip>
#include <KArchiveDirectory>
#include <KArchiveFile>
#include <QXmlStreamReader>

static QString officeText(const QString &path,const QString &ext) {
    KZip zip(path);
    if(!zip.open(QIODevice::ReadOnly)) return {};
    const QString part=ext=="docx"?"word/document.xml":ext=="xlsx"?"xl/sharedStrings.xml":"content.xml";
    const auto file=zip.directory()->file(part);
    if(!file || file->size()>8*1024*1024) return {};
    std::unique_ptr<QIODevice> stream(file->createDevice());
    if(!stream) return {};
    QXmlStreamReader xml(stream.get());
    QString out;
    while(!xml.atEnd() && out.size()<250000) {
        auto token=xml.readNext();
        if(token==QXmlStreamReader::DTD) return {};
        if(xml.isCharacters() && !xml.isWhitespace()) out+=xml.text();
        if(xml.isEndElement() && (xml.name()==u"p" || xml.name()==u"si" || xml.name()==u"h")) out+='\n';
    }
    return out.trimmed();
}

class Preview : public QWidget {
    QLabel *photo=nullptr;
    QImage image;
    void fit() {
        if(photo && !image.isNull())
            photo->setPixmap(QPixmap::fromImage(image.scaled(photo->size()*devicePixelRatioF(),Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        if(photo && !image.isNull()) {
            auto pix=photo->pixmap(); pix.setDevicePixelRatio(devicePixelRatioF()); photo->setPixmap(pix);
        }
    }
    void resizeEvent(QResizeEvent *e) override { QWidget::resizeEvent(e);QTimer::singleShot(0,this,[this]{fit();}); }
public:
    explicit Preview(const QFileInfo &info) {
        setWindowTitle(info.fileName());resize(720,510);
        setObjectName("quickLook");setAttribute(Qt::WA_StyledBackground);
        setStyleSheet("#quickLook {background:#24272c;} QLabel {color:white;} QTextEdit {padding:12px;background:white;color:#181818;}");
        auto layout=new QVBoxLayout(this);
        layout->setContentsMargins(12,12,12,10);
        const QString path=info.absoluteFilePath(),ext=info.suffix().toLower();
        auto mime=QMimeDatabase().mimeTypeForFile(info).name();
        QString type="Metadata";
        QWidget *content=nullptr;
        if(info.isFile() && info.size()<=128*1024*1024) {
            if(mime=="application/pdf") {
                auto pdf=new QPdfDocument(this);
                if(pdf->load(path)==QPdfDocument::Error::None) {
                    auto view=new QPdfView;
                    view->setDocument(pdf);view->setPageMode(QPdfView::PageMode::MultiPage);
                    view->setZoomMode(QPdfView::ZoomMode::FitToWidth);content=view;
                    type=QString("PDF  ·  %1 pages").arg(pdf->pageCount());
                }
            } else if(mime.startsWith("image/")) {
                QImageReader reader(path);reader.setAutoTransform(true);
                const auto size=reader.size();
                if(size.isValid() && qint64(size.width())*size.height()<80000000) {
                    reader.setScaledSize(size.scaled(2400,1800,Qt::KeepAspectRatio).boundedTo(size));
                    image=reader.read();
                    if(!image.isNull()) {
                        photo=new QLabel;photo->setAlignment(Qt::AlignCenter);
                        photo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
                        content=photo;type=QString("%1 × %2").arg(size.width()).arg(size.height());
                    }
                }
            } else {
                QString text;
                if(mime.startsWith("text/") || mime=="application/json" || mime=="application/xml") {
                    QFile file(path);
                    if(file.open(QIODevice::ReadOnly)) text=QString::fromUtf8(file.read(512*1024));
                } else if(QStringList{"odt","ods","odp","docx","xlsx"}.contains(ext)) {
                    text=officeText(path,ext);
                }
                if(!text.isEmpty()) {
                    auto edit=new QTextEdit;edit->setReadOnly(true);edit->setPlainText(text);
                    content=edit;type="Text preview";
                }
            }
        }
        if(info.isFile() && (mime.startsWith("video/") || mime.startsWith("audio/")) &&
           !mime.contains("mpegurl") && !mime.contains("playlist")) {
            auto player=new QMediaPlayer(this);
            auto output=new QAudioOutput(player);player->setAudioOutput(output);
            auto area=new QWidget;auto v=new QVBoxLayout(area);
            if(mime.startsWith("video/")) {
                auto video=new QVideoWidget; player->setVideoOutput(video);v->addWidget(video,1);
            } else {
                auto icon=new QLabel;icon->setPixmap(QIcon::fromTheme("audio-x-generic").pixmap(160,160));
                icon->setAlignment(Qt::AlignCenter); v->addWidget(icon,1);
            }
            auto seek=new QSlider(Qt::Horizontal);auto play=new QPushButton("Play");
            v->addWidget(seek);v->addWidget(play,0,Qt::AlignCenter);
            connect(play,&QPushButton::clicked,this,[player]{player->isPlaying()?player->pause():player->play();});
            connect(player,&QMediaPlayer::playingChanged,this,[play](bool on){play->setText(on?"Pause":"Play");});
            connect(player,&QMediaPlayer::durationChanged,seek,[seek](qint64 n){seek->setRange(0,int(n));});
            connect(player,&QMediaPlayer::positionChanged,seek,[seek](qint64 n){if(!seek->isSliderDown())seek->setValue(int(n));});
            connect(seek,&QSlider::sliderMoved,player,&QMediaPlayer::setPosition);
            connect(player,&QMediaPlayer::errorOccurred,play,[play]{play->setText("Cannot play file");play->setEnabled(false);});
            player->setSource(QUrl::fromLocalFile(path));content=area;type="Media";
        }
        if(!content) {
            auto label=new QLabel; label->setTextFormat(Qt::PlainText);
            label->setText(info.fileName()+"\n\n"+mime+"\n\n"+info.lastModified().toString());
            label->setAlignment(Qt::AlignCenter);content=label;
        }
        layout->addWidget(content,1);
        auto foot=new QHBoxLayout;
        foot->addWidget(new QLabel(type+"   •   "+QLocale().formattedDataSize(info.size())+"   •   "+info.lastModified().toString("d MMM yyyy  HH:mm")));
        auto done=new QPushButton("Done");connect(done,&QPushButton::clicked,this,&QWidget::close);
        foot->addStretch();foot->addWidget(done);layout->addLayout(foot);
        for(auto key:{Qt::Key_Space,Qt::Key_Escape})
            new QShortcut(QKeySequence(key),this,[this]{close();});
        setProperty("previewType",type);
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setDesktopFileName("org.glacier.preview");
    app.setApplicationDisplayName("Quick Look");
    if(argc<2) return 2;
    QFileInfo info(app.arguments()[1]);
    if(!info.exists() || (!info.isFile() && !info.isDir())) return 2;
    Preview view(info); view.show();
    if(argc==4 && app.arguments()[2]=="--capture") {
        QTimer::singleShot(480,&view,[&]{
            qInfo().noquote()<<view.property("previewType").toString();
            app.exit(view.grab().save(app.arguments()[3])?0:1);
        });
    }
    return app.exec();
}

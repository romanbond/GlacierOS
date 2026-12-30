#include "window.h"

namespace Glacier {
namespace {
// Formatted documents carry text and formatting only. Do not load linked resources.
class Paper final : public QTextEdit {
  public:
    QVariant loadResource(int, const QUrl &) override { return {}; }
};
class Ruler final : public QWidget {
  public:
    Ruler() { setFixedHeight(24); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#ececec"));
        p.setPen(QColor("#959595"));
        p.drawLine(0, 23, width(), 23);
        p.setFont(QFont("Noto Sans", 8));
        for (int i = 0; 16 + i * 9 < width(); ++i) {
            int x = 16 + i * 9;
            p.drawLine(x, 22, x, i % 4 ? 18 : 14);
            if (i % 8 == 0)
                p.drawText(x - 9, 0, 18, 14, Qt::AlignCenter, QString::number(i / 8));
        }
        p.setBrush(QColor("#418ddb"));
        p.setPen(QColor("#2260ae"));
        p.drawPolygon(QPolygon{{11, 14}, {21, 14}, {16, 21}});
    }
};
class Editor final : public Window {
    Paper *paper = new Paper;
    QString path;
    bool rich = false, crlf = false, bom = false;
    QDateTime modified;
    QLabel *position = new QLabel;
    void title() {
        setWindowTitle((path.isEmpty() ? QString("Untitled") : QFileInfo(path).fileName()) + "[*]");
    }
    bool save(bool choose = false) {
        QString destination = path;
        if (choose || path.isEmpty()) {
            destination = QFileDialog::getSaveFileName(
                this, "Save As",
                path.isEmpty() ? QDir::homePath() + "/Documents/Untitled" + (rich ? ".html" : ".txt")
                               : path,
                rich ? "Formatted text (*.html *.htm);;Plain text (*.txt)"
                     : "Plain text (*.txt);;Formatted text (*.html *.htm);;All files (*)");
            if (destination.isEmpty())
                return false;
        }
        bool wasRich = rich;
        bool html = QStringList{"html", "htm"}.contains(QFileInfo(destination).suffix().toLower());
        if (rich && !html &&
            QMessageBox::question(this, "Save Plain Text", "Remove formatting in the saved copy?",
                                  QMessageBox::Save | QMessageBox::Cancel,
                                  QMessageBox::Cancel) != QMessageBox::Save)
            return false;
        if (path == destination && QFileInfo(path).lastModified() != modified &&
            QMessageBox::question(this, "File Changed", "The file changed on disk. Replace it?",
                                  QMessageBox::Yes | QMessageBox::Cancel,
                                  QMessageBox::Cancel) != QMessageBox::Yes)
            return false;
        auto text = html ? paper->toHtml() : paper->toPlainText();
        if (!html && crlf)
            text.replace("\n", "\r\n");
        auto bytes = text.toUtf8();
        if (bom)
            bytes.prepend("\xef\xbb\xbf");
        QSaveFile out(destination);
        if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) {
            problem(out.errorString());
            return false;
        }
        path = destination;
        modified = QFileInfo(path).lastModified();
        rich = html;
        if (wasRich && !rich) {
            int position = paper->textCursor().position();
            paper->setPlainText(paper->toPlainText());
            auto cursor = paper->textCursor();
            cursor.setPosition(qMin(position, paper->document()->characterCount() - 1));
            paper->setTextCursor(cursor);
        }
        paper->document()->setModified(false);
        title();
        return true;
    }
    void closeEvent(QCloseEvent *e) override {
        if (!paper->document()->isModified())
            return;
        auto answer = QMessageBox::question(this, "Save Changes", "Save changes before closing?",
                                            QMessageBox::Save | QMessageBox::Cancel | QMessageBox::Discard,
                                            QMessageBox::Save);
        if (answer == QMessageBox::Cancel || (answer == QMessageBox::Save && !save()))
            e->ignore();
    }
    void format(QTextCharFormat fmt) {
        rich = true;
        paper->mergeCurrentCharFormat(fmt);
        paper->setFocus();
    }

  public:
    explicit Editor() : Window("Untitled", 708, 530) {
        title();
        toolbar();
        auto edit = menuBar()->addMenu("&Edit"), style = menuBar()->addMenu("F&ormat"),
             view = menuBar()->addMenu("&View");
        action(file, "New", QKeySequence::New, [] { launch("editor"); });
        action(file, "Open…", QKeySequence::Open, [this] {
            auto p = QFileDialog::getOpenFileName(this, "Open Document");
            if (!p.isEmpty())
                launch("editor", p);
        });
        action(file, "Save", QKeySequence::Save, [this] { save(); });
        action(file, "Save As…", QKeySequence::SaveAs, [this] { save(true); });
        action(file, "Export as PDF…", {}, [this] {
            auto p = QFileDialog::getSaveFileName(this, "Export as PDF", "Document.pdf", "PDF (*.pdf)");
            if (!p.isEmpty()) {
                QPrinter printer;
                printer.setOutputFormat(QPrinter::PdfFormat);
                printer.setOutputFileName(p);
                paper->print(&printer);
            }
        });
        action(file, "Print…", QKeySequence::Print, [this] {
            QPrinter printer;
            QPrintDialog d(&printer, this);
            if (d.exec())
                paper->print(&printer);
        });
        action(edit, "Undo", QKeySequence::Undo, [this] { paper->undo(); });
        action(edit, "Redo", QKeySequence::Redo, [this] { paper->redo(); });
        edit->addSeparator();
        action(edit, "Cut", QKeySequence::Cut, [this] { paper->cut(); });
        action(edit, "Copy", QKeySequence::Copy, [this] { paper->copy(); });
        action(edit, "Paste", QKeySequence::Paste, [this] { paper->paste(); });
        action(edit, "Select All", QKeySequence::SelectAll, [this] { paper->selectAll(); });
        auto wrap = new QWidget;
        auto v = new QVBoxLayout(wrap);
        v->setContentsMargins(0, 0, 0, 0);
        v->setSpacing(0);
        auto ruler = new Ruler;
        v->addWidget(ruler);
        v->addWidget(paper);
        setCentralWidget(wrap);
        paper->setFrameShape(QFrame::NoFrame);
        paper->setAcceptRichText(false);
        paper->document()->setDocumentMargin(16);
        paper->setFont(QFont("Noto Sans", 12));
        auto find = new QWidget;
        auto row = new QHBoxLayout(find);
        row->setContentsMargins(8, 4, 8, 4);
        auto term = new QLineEdit;
        term->setPlaceholderText("Find");
        auto replacement = new QLineEdit;
        replacement->setPlaceholderText("Replace with");
        auto next = new QPushButton("Next"), replace = new QPushButton("Replace"),
             done = new QPushButton("Done");
        row->addWidget(term);
        row->addWidget(replacement);
        row->addWidget(next);
        row->addWidget(replace);
        row->addWidget(done);
        v->addWidget(find);
        find->hide();
        action(edit, "Find and Replace…", QKeySequence::Find, [=] {
            find->show();
            term->setFocus();
            term->selectAll();
        });
        connect(done, &QPushButton::clicked, find, &QWidget::hide);
        connect(term, &QLineEdit::returnPressed, next, &QPushButton::click);
        connect(next, &QPushButton::clicked, this, [=] {
            if (!term->text().isEmpty() && !paper->find(term->text())) {
                paper->moveCursor(QTextCursor::Start);
                paper->find(term->text());
            }
        });
        connect(replace, &QPushButton::clicked, this, [=] {
            if (!term->text().isEmpty() &&
                !paper->textCursor().selectedText().compare(term->text(), Qt::CaseInsensitive))
                paper->insertPlainText(replacement->text());
            next->click();
        });
        auto families = new QFontComboBox;
        families->setFixedWidth(176);
        families->setCurrentFont(paper->font());
        bar->addWidget(families);
        auto size = new QComboBox;
        size->setEditable(true);
        size->setFixedWidth(63);
        size->addItems({"9", "10", "11", "12", "14", "16", "18", "24", "36", "48", "72"});
        size->setCurrentText("12");
        bar->addWidget(size);
        connect(families, &QFontComboBox::currentFontChanged, this, [this](QFont font) {
            QTextCharFormat f;
            f.setFontFamilies({font.family()});
            format(f);
        });
        auto setSize = [this, size] {
            int n = size->currentText().toInt();
            if (n >= 6 && n <= 200) {
                QTextCharFormat f;
                f.setFontPointSize(n);
                format(f);
            }
        };
        connect(size, &QComboBox::activated, this, setSize);
        connect(size->lineEdit(), &QLineEdit::returnPressed, this, setSize);
        bar->addSeparator();
        auto bold = action(style, "Bold", QKeySequence::Bold, [this] {
            QTextCharFormat f;
            f.setFontWeight(paper->fontWeight() >= QFont::Bold ? QFont::Normal : QFont::Bold);
            format(f);
        });
        auto italic = action(style, "Italic", QKeySequence::Italic, [this] {
            QTextCharFormat f;
            f.setFontItalic(!paper->fontItalic());
            format(f);
        });
        auto underline = action(style, "Underline", QKeySequence::Underline, [this] {
            QTextCharFormat f;
            f.setFontUnderline(!paper->fontUnderline());
            format(f);
        });
        for (auto a : {bold, italic, underline})
            a->setCheckable(true);
        auto b = tool(bold, "B");
        auto i = tool(italic, "I");
        auto u = tool(underline, "U");
        b->setStyleSheet("font-weight:bold");
        i->setStyleSheet("font-style:italic");
        u->setStyleSheet("text-decoration:underline");
        bar->addSeparator();
        for (auto entry : QList<QPair<QString, Qt::Alignment>>{{"left", Qt::AlignLeft},
                                                               {"center", Qt::AlignCenter},
                                                               {"right", Qt::AlignRight},
                                                               {"justify", Qt::AlignJustify}}) {
            tool(action(style, "Align " + entry.first, {},
                        [this, entry] {
                            rich = true;
                            paper->setAlignment(entry.second);
                        }),
                 "≡", "format-justify-" + (entry.first == "justify" ? QString("fill") : entry.first));
        }
        tool(action(style, "Text Color…", {},
                    [this] {
                        auto c = QColorDialog::getColor(paper->textColor(), this);
                        if (c.isValid()) {
                            rich = true;
                            paper->setTextColor(c);
                        }
                    }),
             "A", "format-text-color");
        connect(paper, &QTextEdit::currentCharFormatChanged, this, [=](const QTextCharFormat &f) {
            QSignalBlocker block(families);
            families->setCurrentFont(paper->currentFont());
            size->setCurrentText(QString::number(paper->currentFont().pointSize()));
            bold->setChecked(f.fontWeight() >= QFont::Bold);
            italic->setChecked(f.fontItalic());
            underline->setChecked(f.fontUnderline());
        });
        action(view, "Toggle Ruler", {}, [ruler] { ruler->setVisible(!ruler->isVisible()); });
        action(view, "Toggle Word Wrap", {}, [this] {
            paper->setLineWrapMode(paper->lineWrapMode() == QTextEdit::NoWrap ? QTextEdit::WidgetWidth
                                                                              : QTextEdit::NoWrap);
        });
        statusBar()->addWidget(position);
        auto update = [this] {
            auto c = paper->textCursor();
            position->setText(
                QString("Line %1    Column %2").arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1));
        };
        connect(paper, &QTextEdit::cursorPositionChanged, this, update);
        update();
        connect(paper->document(), &QTextDocument::modificationChanged, this, &QWidget::setWindowModified);
        finish();
        paper->setFocus();
    }
    bool load(QString name) {
        if (name.isEmpty())
            return true;
        QFile input(name);
        if (!QFileInfo(name).isFile() || !input.open(QIODevice::ReadOnly) ||
            input.size() > 16 * 1024 * 1024) {
            problem("Open a readable UTF-8 document up to 16 MiB.");
            return false;
        }
        auto data = input.readAll();
        if (data.contains('\0') || !data.isValidUtf8()) {
            problem("This document is not UTF-8 text.");
            return false;
        }
        path = name;
        modified = QFileInfo(path).lastModified();
        rich = QStringList{"html", "htm"}.contains(QFileInfo(name).suffix().toLower());
        crlf = data.contains("\r\n");
        bom = data.startsWith("\xef\xbb\xbf");
        if (rich)
            paper->setHtml(QString::fromUtf8(data));
        else
            paper->setPlainText(QString::fromUtf8(data));
        title();
        paper->document()->setModified(false);
        return true;
    }
};
} // namespace
Window *editor(QString path) {
    auto w = new Editor;
    if (w->load(path))
        return w;
    delete w;
    return nullptr;
}
} // namespace Glacier

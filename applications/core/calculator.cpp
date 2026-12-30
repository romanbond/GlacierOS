#include "window.h"
#include "../../desktop/math.h"

namespace Glacier {
namespace {
class Calculator final : public Window {
    QLineEdit *display = new QLineEdit;
    QListWidget *tape = new QListWidget;
    double memory = 0;
    bool result = false;
    void answer(double v) {
        display->setText(std::isfinite(v) ? QString::number(v, 'g', 12) : "Error");
        result = true;
    }
    void press(QString key) {
        QString s = display->text();
        auto value = Arithmetic::evaluate(s);
        bool op = QStringList{"+", "−", "×", "÷"}.contains(key);
        if (key == "AC") {
            display->setText("0");
            result = false;
        } else if (key == "⌫") {
            display->backspace();
            result = false;
        } else if (key == "mc")
            memory = 0;
        else if (key == "mr")
            answer(memory);
        else if (key == "m+" || key == "m−") {
            if (value) {
                memory += (key == "m+" ? 1 : -1) * value->toDouble();
                result = true;
            }
        } else if (key == "=" ||
                   QStringList{"±", "%", "√", "x²", "1/x", "sin", "cos", "tan", "log", "ln"}.contains(
                       key)) {
            if (!value) {
                display->setText("Error");
                result = true;
                return;
            }
            double n = value->toDouble();
            if (key == "=") {
                tape->addItem(s + " = " + *value);
                tape->scrollToBottom();
                answer(n);
            }
            if (key == "±")
                answer(-n);
            if (key == "%")
                answer(n / 100);
            if (key == "√")
                answer(std::sqrt(n));
            if (key == "x²")
                answer(n * n);
            if (key == "1/x")
                answer(1 / n);
            if (key == "sin")
                answer(std::sin(n));
            if (key == "cos")
                answer(std::cos(n));
            if (key == "tan")
                answer(std::tan(n));
            if (key == "log")
                answer(std::log10(n));
            if (key == "ln")
                answer(std::log(n));
        } else {
            if (s == "Error" || (result && !op) || (s == "0" && !op && key != "."))
                display->clear();
            if (op && result)
                display->setCursorPosition(s.size());
            if (key == "π")
                key = "3.14159265359";
            display->insert(key);
            result = false;
        }
        display->setFocus();
    }
    bool eventFilter(QObject *object, QEvent *event) override {
        if (object == display && event->type() == QEvent::KeyPress) {
            auto k = static_cast<QKeyEvent *>(event);
            if (k->key() == Qt::Key_Escape) {
                press("AC");
                return true;
            }
            if (k->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
                return false;
            auto text = k->text();
            if (text.size() == 1 && QString("0123456789.+-*/()=%").contains(text)) {
                press(text.replace("*", "×").replace("/", "÷").replace("-", "−"));
                return true;
            }
        }
        return false;
    }

  public:
    Calculator() : Window("Calculator", 269, 385) {
        auto panel = new QWidget;
        panel->setObjectName("case");
        setCentralWidget(panel);
        panel->setStyleSheet(
            "#case{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #c8c8c8,stop:1 #969696);}"
            "QLineEdit{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #b4bd9a,stop:1 "
            "#e2edce);color:#151e0b;border:2px solid #686956;border-radius:5px;font:24px 'DejaVu Sans "
            "Mono';padding:4px;}"
            "QPushButton{font:17px 'Noto Sans';color:#151515;border-radius:5px;border:1px solid "
            "#666;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 white,stop:.46 #eee,stop:.5 "
            "#d0d0d0,stop:1 #f4f4f4);}"
            "QPushButton[role=aux]{font-size:14px;background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 "
            "#eee,stop:.5 #bbb,stop:1 #ddd);}"
            "QPushButton[role=op]{color:white;font:bold 20px 'Noto "
            "Sans';background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #ffc777,stop:.47 #f6922b,stop:.5 "
            "#e77705,stop:1 #ffad3a);}"
            "QPushButton:pressed{background:#8cabd0;}");
        auto outer = new QHBoxLayout(panel);
        layout()->setSizeConstraint(QLayout::SetFixedSize);
        auto pad = new QGridLayout;
        outer->addLayout(pad);
        pad->setSpacing(5);
        display->setFixedSize(251, 54);
        display->setAlignment(Qt::AlignRight);
        display->setMaxLength(128);
        display->setText("0");
        display->setAccessibleName("Display");
        display->installEventFilter(this);
        connect(display, &QLineEdit::returnPressed, this, [this] { press("="); });
        pad->addWidget(display, 0, 0, 1, 4);
        auto keys = QString("mc m+ m− mr AC ± % ÷ 7 8 9 × 4 5 6 − 1 2 3 + 0 . ⌫ =").split(' ');
        auto button = [this](QString k, QString role) {
            auto b = new QPushButton(k);
            b->setFixedSize(59, 40);
            b->setProperty("role", role);
            b->setFocusPolicy(Qt::NoFocus);
            connect(b, &QPushButton::clicked, this, [this, k] { press(k); });
            return b;
        };
        for (int i = 0; i < keys.size(); ++i)
            pad->addWidget(button(keys[i], i < 7 ? "aux" : i % 4 == 3 ? "op" : "digit"), 1 + i / 4, i % 4);
        auto science = new QWidget;
        auto grid = new QGridLayout(science);
        grid->setContentsMargins(2, 0, 2, 0);
        int index = 0;
        for (auto key : QString("√ x² 1/x π sin cos tan log ln ( )").split(' ')) {
            grid->addWidget(button(key, "aux"), index / 2, index % 2);
            ++index;
        }
        outer->addWidget(science);
        outer->addWidget(tape);
        tape->setFixedWidth(200);
        science->hide();
        tape->hide();
        auto edit = menuBar()->addMenu("&Edit"), view = menuBar()->addMenu("&View");
        action(edit, "Copy", QKeySequence::Copy, [this] { qApp->clipboard()->setText(display->text()); });
        action(edit, "Paste", QKeySequence::Paste, [this] {
            display->setText(qApp->clipboard()->text().left(128));
            result = false;
        });
        action(edit, "Clear Tape", {}, [this] { tape->clear(); });
        action(view, "Scientific (radians)", QKeySequence("Ctrl+2"), [science] {
            science->setVisible(!science->isVisible());
        })->setCheckable(true);
        action(view, "Paper Tape", QKeySequence("Ctrl+T"), [this] {
            tape->setVisible(!tape->isVisible());
        })->setCheckable(true);
        connect(tape, &QListWidget::itemDoubleClicked, this, [this](auto item) {
            display->setText(item->text().section(" = ", -1));
            result = true;
        });
        finish();
        display->setFocus();
    }
};
} // namespace
Window *calculator() {
    return new Calculator;
}
} // namespace Glacier

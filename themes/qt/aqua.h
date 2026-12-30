#pragma once
#include <QProxyStyle>
#include <QColor>

class Aqua final : public QProxyStyle {
public:
    explicit Aqua(bool graphite = false);
    void setGraphite(bool value);
    bool graphite() const { return gray; }
    QColor accent() const;
    QPalette standardPalette() const override;
    void polish(QPalette &) override;
    void polish(QWidget *) override;
    int pixelMetric(PixelMetric, const QStyleOption *, const QWidget *) const override;
    QSize sizeFromContents(ContentsType, const QStyleOption *, const QSize &, const QWidget *) const override;
    void drawPrimitive(PrimitiveElement, const QStyleOption *, QPainter *, const QWidget *) const override;
    void drawControl(ControlElement, const QStyleOption *, QPainter *, const QWidget *) const override;
    void drawComplexControl(ComplexControl, const QStyleOptionComplex *, QPainter *, const QWidget *) const override;
    static void metal(QPainter *, QRectF, bool = false);
private:
    bool gray;
};

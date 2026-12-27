#include "SparklineWidget.hpp"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

SparklineWidget::SparklineWidget(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(24);
    setMaximumHeight(30);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void SparklineWidget::addSample(double value) {
    samples_.push_back(value < 0.0 ? 0.0 : value);
    if (samples_.size() > maxSamples_) samples_.pop_front();
    update();
}

void SparklineWidget::setStrokeColor(const QColor& color) {
    strokeColor_ = color;
    update();
}

void SparklineWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int w = width();
    const int h = height();
    if (w < 8 || h < 8 || samples_.size() < 2) return;

    double maxVal = *std::max_element(samples_.begin(), samples_.end());
    if (maxVal < 1.0) maxVal = 1.0;

    const double padY = 3.0;
    const double usableH = h - padY * 2.0;
    const double stepX = static_cast<double>(w - 2) / static_cast<double>(samples_.size() - 1);

    QPainterPath linePath;
    for (size_t i = 0; i < samples_.size(); ++i) {
        const double x = 1.0 + static_cast<double>(i) * stepX;
        const double norm = samples_[i] / maxVal;
        const double y = (h - padY) - (norm * usableH);
        if (i == 0) linePath.moveTo(x, y);
        else linePath.lineTo(x, y);
    }

    QPainterPath fillPath = linePath;
    fillPath.lineTo(1.0 + static_cast<double>(samples_.size() - 1) * stepX, h - 1.0);
    fillPath.lineTo(1.0, h - 1.0);
    fillPath.closeSubpath();

    QLinearGradient grad(0, 0, 0, h);
    QColor topCol = strokeColor_;
    topCol.setAlpha(75);
    QColor botCol = strokeColor_;
    botCol.setAlpha(4);
    grad.setColorAt(0.0, topCol);
    grad.setColorAt(1.0, botCol);
    p.fillPath(fillPath, grad);

    QPen pen(strokeColor_, 1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.drawPath(linePath);
}

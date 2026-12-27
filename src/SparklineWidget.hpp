#pragma once

#include <QColor>
#include <QWidget>
#include <deque>

class SparklineWidget : public QWidget {
    Q_OBJECT
public:
    explicit SparklineWidget(QWidget* parent = nullptr);

    void addSample(double value);
    void setStrokeColor(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::deque<double> samples_;
    size_t maxSamples_ = 36;
    QColor strokeColor_{"#22d3ee"};
};

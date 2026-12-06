#pragma once

#include "abc/graph_command.hpp"
#include <QRectF>
#include <QString>
#include <optional>
#include <vector>

class QPainter;

namespace abc {

struct PlotLine {
    std::vector<GraphPoint> points;
    std::uint32_t argb=0xffff0000;
    double thickness=1.4;
};

struct PlotChart {
    QString title;
    std::optional<QRectF> range;
    std::vector<PlotLine> lines;
};

void draw_plot_chart(QPainter& painter,const QRectF& area,const PlotChart& chart);

} // namespace abc

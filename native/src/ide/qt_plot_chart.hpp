#pragma once

#include "abc/graph_command.hpp"
#include <QRectF>
#include <QString>
#include <optional>
#include <vector>

class QPainter;

namespace abc {

struct PlotSeries {
    std::vector<GraphPoint> points;
    std::uint32_t argb=0xffff0000;
    double thickness=1.4;
    GraphMarker marker=GraphMarker::none;
    double marker_size=0;
};

struct PlotChart {
    QString title;
    std::optional<QRectF> range;
    std::vector<PlotSeries> series;
};

struct PlotCell {
    std::size_t index=0;
    bool grid=false;
    double margin=0;
};

struct PlotGrid {
    int rows=1,columns=1;
    std::vector<PlotCell> cells;
};

void draw_plot_chart(QPainter& painter,const QRectF& area,const PlotChart& chart,bool compact=false);
void draw_plot_layout(QPainter&,const QRectF&,std::span<const PlotChart>,
    std::span<const PlotGrid>,std::span<const PlotCell>);

} // namespace abc

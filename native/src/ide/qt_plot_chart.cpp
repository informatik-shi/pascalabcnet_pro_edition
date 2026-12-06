#include "qt_plot_chart.hpp"

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <limits>

namespace abc {
namespace {

QRectF plot_range(const PlotChart& chart){
    if(chart.range)return *chart.range;
    double left=std::numeric_limits<double>::infinity(),right=-left,low=left,high=-left;
    for(const auto& line:chart.lines){
        for(const auto point:line.points){
            left=std::min(left,point.x);
            right=std::max(right,point.x);
            low=std::min(low,point.y);
            high=std::max(high,point.y);
        }
    }
    if(!std::isfinite(left))return QRectF(0,0,1,1);
    if(left==right){left-=0.5;right+=0.5;}
    if(low==high){low-=0.5;high+=0.5;}
    const auto x_margin=(right-left)*0.05,y_margin=(high-low)*0.05;
    return QRectF(left-x_margin,low-y_margin,right-left+2*x_margin,high-low+2*y_margin);
}

double tick_step(double span,double pixels,double separation){
    const auto wanted=span/std::max(2.0,pixels/separation);
    const auto magnitude=std::pow(10.0,std::floor(std::log10(wanted)));
    if(!std::isfinite(magnitude) || magnitude<=0)return wanted;
    for(double multiple:{1,2,5,10}){
        const auto step=multiple*magnitude;
        if(step>=wanted)return step;
    }
    return wanted;
}

std::vector<double> ticks(double low,double high,double step){
    std::vector<double> values;
    if(!std::isfinite(step) || step<=0)return values;
    const auto first=std::ceil(low/step-1e-10);
    for(int index=0;index<128;++index){
        const auto value=(first+index)*step;
        if(!std::isfinite(value) || value>high+step*1e-10)break;
        if(!values.empty() && value<=values.back())break;
        values.push_back(value==0 ? 0 : value);
    }
    return values;
}

QString axis_label(double value){
    return QString::number(value,'g',8);
}

} // namespace

void draw_plot_chart(QPainter& painter,const QRectF& area,const PlotChart& chart){
    painter.save();
    painter.setClipRect(area);
    painter.fillRect(area,Qt::white);
    auto label_font=painter.font();
    label_font.setPixelSize(12);
    painter.setFont(label_font);
    const auto range=plot_range(chart);
    const bool titled=!chart.title.isEmpty();
    const auto y_step=tick_step(range.height(),area.height(),70);
    const auto y_values=ticks(range.top(),range.bottom(),y_step);
    qreal left_margin=18;
    const QFontMetricsF metrics(label_font);
    for(const auto value:y_values)left_margin=std::max(left_margin,metrics.horizontalAdvance(axis_label(value))+10);
    const auto plot=area.adjusted(left_margin,titled ? 23 : 8,-2,-27);
    if(plot.width()<=0 || plot.height()<=0){
        painter.restore();
        return;
    }
    const auto x_step=tick_step(range.width(),plot.width(),85);
    const auto x_values=ticks(range.left(),range.right(),x_step);
    const auto x_at=[&](double value){return plot.left()+plot.width()*((value-range.left())/range.width());};
    const auto y_at=[&](double value){return plot.bottom()-plot.height()*((value-range.top())/range.height());};
    painter.fillRect(plot,QColor(252,252,252));
    painter.setPen(QColor(192,192,192));
    for(const auto value:x_values)painter.drawLine(QPointF(x_at(value),plot.top()),QPointF(x_at(value),plot.bottom()));
    for(const auto value:y_values)painter.drawLine(QPointF(plot.left(),y_at(value)),QPointF(plot.right(),y_at(value)));
    painter.setPen(Qt::black);
    painter.drawRect(plot);

    for(const auto tick:ticks(range.left(),range.right(),x_step/4))
        painter.drawLine(QPointF(x_at(tick),plot.bottom()),QPointF(x_at(tick),plot.bottom()+5));
    for(const auto tick:ticks(range.top(),range.bottom(),y_step/4))
        painter.drawLine(QPointF(plot.left()-5,y_at(tick)),QPointF(plot.left(),y_at(tick)));
    for(const auto value:x_values){
        const auto x=x_at(value);
        painter.drawLine(QPointF(x,plot.bottom()),QPointF(x,plot.bottom()+9));
        painter.drawText(QRectF(x-24,plot.bottom()+9,48,17),Qt::AlignHCenter|Qt::AlignVCenter,axis_label(value));
    }
    for(const auto value:y_values){
        const auto y=y_at(value);
        painter.drawLine(QPointF(plot.left()-9,y),QPointF(plot.left(),y));
        painter.drawText(QRectF(area.left(),y-8,left_margin-10,16),Qt::AlignRight|Qt::AlignVCenter,axis_label(value));
    }
    if(titled){
        auto title_font=label_font;
        title_font.setPixelSize(15);
        painter.setFont(title_font);
        painter.drawText(QRectF(plot.left(),area.top(),plot.width(),plot.top()-area.top()),
            Qt::AlignCenter,chart.title);
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setClipRect(plot,Qt::IntersectClip);
    for(const auto& line:chart.lines){
        if(line.points.empty())continue;
        QPainterPath path;
        path.moveTo(x_at(line.points.front().x),y_at(line.points.front().y));
        for(const auto point:std::span(line.points).subspan(1))path.lineTo(x_at(point.x),y_at(point.y));
        painter.setPen(QPen(QColor::fromRgba(line.argb),line.thickness));
        painter.drawPath(path);
    }
    painter.restore();
}

} // namespace abc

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
    for(const auto& series:chart.series){
        for(const auto point:series.points){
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

void draw_marker(QPainter& painter,const PlotSeries& series,QPointF center,QColor color){
    const auto size=series.marker_size,outline=series.thickness;
    if(size<=0)return;
    const auto radius=std::max(0.0,(size-outline)/2);
    const QPointF horizontal(radius,0),vertical(0,radius);
    painter.setPen(outline>0 ? QPen(Qt::black,outline) : QPen(Qt::NoPen));
    painter.setBrush(color);
    switch(series.marker){
    case GraphMarker::circle:
        painter.drawEllipse(center,radius,radius);
        break;
    case GraphMarker::box:
        painter.drawRect(QRectF(center-horizontal-vertical,center+horizontal+vertical));
        break;
    case GraphMarker::triangle:{
        const auto half=size/2;
        const QPointF bottom(0,half*0.65),side(half,0);
        painter.drawPolygon(QPolygonF{center-QPointF(0,half*1.25),center+bottom+side,center+bottom-side});
        break;
    }
    case GraphMarker::diamond:{
        const auto half_diagonal=radius*std::sqrt(2.0);
        painter.drawPolygon(QPolygonF{center-QPointF(0,half_diagonal),center+QPointF(half_diagonal,0),
            center+QPointF(0,half_diagonal),center-QPointF(half_diagonal,0)});
        break;
    }
    case GraphMarker::cross:{
        if(outline<=0)break;
        const QPointF x_arm(size/2,0),y_arm(0,size/2);
        painter.setPen(QPen(color,std::max(1.0,outline/1.4)));
        painter.drawLine(center-x_arm,center+x_arm);
        painter.drawLine(center-y_arm,center+y_arm);
        break;
    }
    case GraphMarker::none:
        break;
    }
}

} // namespace

void draw_plot_chart(QPainter& painter,const QRectF& area,const PlotChart& chart,bool compact){
    painter.save();
    painter.setClipRect(area);
    painter.fillRect(area,Qt::white);
    auto label_font=painter.font();
    label_font.setPixelSize(12);
    painter.setFont(label_font);
    const auto range=plot_range(chart);
    const bool titled=!chart.title.isEmpty();
    const auto y_step=tick_step(range.height(),area.height(),compact ? 44 : 70);
    const auto y_values=ticks(range.top(),range.bottom(),y_step);
    qreal left_margin=compact ? 27 : 18;
    const QFontMetricsF metrics(label_font);
    for(const auto value:y_values)left_margin=std::max(left_margin,metrics.horizontalAdvance(axis_label(value))+10);
    const auto plot=area.adjusted(left_margin,titled ? 23 : 8,-2,compact ? -28 : -27);
    if(plot.width()<=0 || plot.height()<=0){
        painter.restore();
        return;
    }
    double padding=0;
    for(const auto& series:chart.series)padding=std::max(padding,series.marker_size/2);
    padding=std::min(padding,std::min(plot.width(),plot.height())/4);
    const auto area_for_values=plot.adjusted(padding,padding,-padding,-padding);
    const auto x_step=tick_step(range.width(),area_for_values.width(),compact ? 24 : 85);
    const auto x_values=ticks(range.left(),range.right(),x_step);
    const auto x_at=[&](double value){
        return area_for_values.left()+area_for_values.width()*((value-range.left())/range.width());
    };
    const auto y_at=[&](double value){
        return area_for_values.bottom()-area_for_values.height()*((value-range.top())/range.height());
    };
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
        const auto label=axis_label(value);
        const auto width=std::min(area.width(),metrics.horizontalAdvance(label)+2);
        const auto left=std::clamp(x-width/2,area.left(),area.right()-width);
        painter.drawText(QRectF(left,plot.bottom()+9,width,17),Qt::AlignHCenter|Qt::AlignVCenter,label);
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
    for(const auto& series:chart.series){
        if(series.points.empty())continue;
        const auto color=QColor::fromRgba(series.argb);
        if(series.marker!=GraphMarker::none){
            painter.setRenderHint(QPainter::Antialiasing,series.marker!=GraphMarker::cross);
            for(const auto point:series.points)
                draw_marker(painter,series,QPointF(x_at(point.x),y_at(point.y)),color);
            continue;
        }
        if(series.thickness<=0)continue;
        painter.setRenderHint(QPainter::Antialiasing);
        QPainterPath path;
        path.moveTo(x_at(series.points.front().x),y_at(series.points.front().y));
        for(const auto point:std::span(series.points).subspan(1))path.lineTo(x_at(point.x),y_at(point.y));
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color,series.thickness));
        painter.drawPath(path);
    }
    painter.restore();
}

void draw_plot_layout(QPainter& painter,const QRectF& area,std::span<const PlotChart> charts,
    std::span<const PlotGrid> grids,std::span<const PlotCell> root){
    struct CellArea {
        PlotCell cell;
        QRectF area;
    };
    std::vector<CellArea> pending;
    const auto push_cells=[&](const QRectF& region,std::span<const PlotCell> cells,std::size_t rows,std::size_t columns){
        if(cells.empty() || region.isEmpty())return;
        if(!rows && !columns)rows=columns=static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(cells.size()))));
        if(!rows)rows=(cells.size()-1)/columns+1;
        if(!columns)columns=(cells.size()-1)/rows+1;
        const auto width=region.width()/columns,height=region.height()/rows;
        for(auto n=cells.size();n>0;--n){
            const auto row=(n-1)/columns,column=(n-1)%columns;
            if(row>=rows)continue;
            const auto& cell=cells[n-1];
            const auto margin=cell.margin;
            const QRectF slot(region.x()+width*column,region.y()+height*row,width,height);
            const auto content=slot.adjusted(margin,margin,-margin,-margin).intersected(region);
            if(!content.isEmpty())pending.push_back({cell,content});
        }
    };
    push_cells(area,root,root.size(),1);
    while(!pending.empty()){
        auto item=pending.back();
        pending.pop_back();
        if(item.cell.grid){
            const auto& grid=grids[item.cell.index];
            push_cells(item.area,grid.cells,grid.rows,grid.columns);
        }else{
            const bool compact=item.area.width()<area.width()*0.8 || item.area.height()<area.height()*0.8;
            draw_plot_chart(painter,item.area,charts[item.cell.index],compact);
        }
    }
}

} // namespace abc

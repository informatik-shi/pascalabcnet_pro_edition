#include "qt_graph_host.hpp"
#include "message_dialog.hpp"
#include "../graph3d_scene.hpp"
#include "../termination.hpp"

#include <QDialog>
#include <QBrush>
#include <QEventLoop>
#include <QGuiApplication>
#include <QScreen>
#include <QFileInfo>
#include <QFont>
#include <QFontMetricsF>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QRawFont>
#include <QSaveFile>
#include <QStringList>
#include <QVBoxLayout>
#include <QtEndian>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <iostream>
#include <vector>

namespace abc {
namespace {

bool valid_abc_size(double width,double height){
    const auto side=[](double n){return std::isfinite(n) && n>=1 && n<=16384 && std::floor(n)==n;};
    return side(width) && side(height) && width*height<=67108864;
}

constexpr int canvas_side_limit=4096;

struct CanvasTextLayout {
    QFont font;
    QStringList lines;
    GraphTextMetrics size;
    double ascent=0, line_spacing=0;
};

CanvasTextLayout layout_text(const GraphCommand& command,const QPaintDevice& device){
    CanvasTextLayout layout;
    layout.font.setFamily(QString::fromUtf16(command.font_family.data(),static_cast<qsizetype>(command.font_family.size())));
    layout.font.setPointSizeF(command.font_size*72.0/device.logicalDpiY());
    layout.font.setBold(command.font_style==GraphFontStyle::bold || command.font_style==GraphFontStyle::bold_italic);
    layout.font.setItalic(command.font_style==GraphFontStyle::italic || command.font_style==GraphFontStyle::bold_italic);
    if(command.text.empty())return layout;
    auto text=QString::fromUtf16(command.text.data(),static_cast<qsizetype>(command.text.size()));
    text.replace(QStringLiteral("\r\n"),QStringLiteral("\n"));
    text.replace(u'\r',u'\n');
    layout.lines=text.split(u'\n');
    const QFontMetricsF metrics(layout.font,&device);
    auto design_font=layout.font;
    design_font.setHintingPreference(QFont::PreferNoHinting);
    const QFontMetricsF design_metrics(design_font,&device);
    for(const auto& line:layout.lines){
        auto end=line.size();
        while(end>0 && line[end-1].isSpace())--end;
        layout.size.width=std::max(layout.size.width,design_metrics.horizontalAdvance(line.left(end)));
    }
    layout.ascent=metrics.ascent();
    layout.line_spacing=metrics.lineSpacing();
    // Include the font's horizontal line gap in the GraphWPF line advance.
    const auto raw=QRawFont::fromFont(design_font);
    const auto horizontal_header=raw.fontTable("hhea");
    if(horizontal_header.size()>=10 && raw.unitsPerEm()>0){
        const auto metric=[&](int offset){return qFromBigEndian<qint16>(horizontal_header.constData()+offset);};
        const auto design_height=metric(4)-metric(6)+std::max(0,int(metric(8)));
        if(design_height>0)layout.line_spacing=command.font_size*design_height/raw.unitsPerEm();
    }
    layout.size.height=layout.line_spacing*layout.lines.size();
    return layout;
}

int canvas_size(double value, SourceLocation location) {
    if(!std::isfinite(value) || value<1 || value>canvas_side_limit)
        throw Error("E_RANGE",location,"GraphWPF canvas dimensions must be in [1,4096]",
            "Размеры холста GraphWPF должны быть в диапазоне [1,4096]");
    return static_cast<int>(std::lround(value));
}

QImage make_canvas(int width, int height, SourceLocation location) {
    QImage canvas(width,height,QImage::Format_ARGB32_Premultiplied);
    if(canvas.isNull())
        throw Error("E_LIMIT",location,"Cannot allocate the GraphWPF canvas",
            "Не удалось выделить память для холста GraphWPF");
    canvas.fill(Qt::white);
    return canvas;
}

} // namespace

QtGraphHost& QtGraphHost::abc_surface(){
    if(!abc_)abc_=std::make_unique<QtGraphHost>(GraphSurface::abc);
    return *abc_;
}

void QtGraphHost::ensure_image(SourceLocation location) {
    if(image_.isNull()) image_=make_canvas(800,600,location);
}

void QtGraphHost::resize(double width, double height, SourceLocation location) {
    const auto w=canvas_size(width,location);
    const auto h=canvas_size(height,location);
    if(image_.width()==w && image_.height()==h) return;
    auto scaled=make_canvas(w,h,location);
    if(!image_.isNull()) {
        QPainter painter(&scaled);
        painter.drawImage(0,0,image_);
    }
    image_=std::move(scaled);
}

const QImage& QtGraphHost::load_image(std::u16string_view path,SourceLocation location){
    const auto filename=QStringView(path).toString();
    const auto found=bitmaps_.constFind(filename);
    if(found!=bitmaps_.cend())return *found;
    QImageReader reader(filename);
    auto bitmap=reader.read();
    if(bitmap.isNull()){
        const auto detail=reader.errorString().toUtf8();
        throw Error("E_IO",location,"Cannot read the GraphWPF image ("+detail.toStdString()+")",
            "Не удалось прочитать изображение GraphWPF ("+detail.toStdString()+")");
    }
    return *bitmaps_.insert(filename,std::move(bitmap));
}

QImage QtGraphHost::rendered_canvas() const {
    if(surface_==GraphSurface::abc)
        return image_.copy(0,0,std::min(image_.width(),view_width_),std::min(image_.height(),view_height_));
    if(!plot_root_.empty()){
        QImage result=image_;
        QPainter painter(&result);
        draw_plot_layout(painter,QRectF(0,0,image_.width(),image_.height()),plots_,plot_grids_,plot_root_);
        painter.end();
        return result;
    }
    if(!turtle_visible_)return image_;
    const QImage sprite(QStringLiteral(":/abc/turtle.png"));
    if(sprite.isNull())return image_;
    QImage result=image_;
    QPainter painter(&result);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.translate(turtle_x_,turtle_y_);
    painter.rotate(std::remainder(turtle_angle_,360.0)+90);
    painter.drawImage(QRectF(-12,-12,24,24),sprite);
    painter.end();
    return result;
}

void QtGraphHost::activate_scene(SourceLocation location){
    ensure_image(location);
    if(scene_active_)return;
    scene_active_=true;
    title_=QStringLiteral("3D графика");
}

QImage QtGraphHost::rendered_scene(int factor,SourceLocation location) const {
    const auto width=image_.width()*factor,height=image_.height()*factor;
    if(width>4096 || height>4096)
        throw Error("E_LIMIT",location,"Graph3D output dimensions exceed 4096 pixels",
            "Размеры изображения Graph3D превышают 4096 пикселей");
    try {
        const auto pixels=graph3d::render_scene(width,height,camera_,solids_,background_3d_);
        const QImage view(reinterpret_cast<const uchar*>(pixels.data()),width,height,QImage::Format_ARGB32);
        QImage canvas=view.copy();
        if(canvas.isNull())throw std::bad_alloc{};
        if(show_guides_3d_){
            QPainter painter(&canvas);
            painter.setRenderHint(QPainter::Antialiasing);
            const QPoint origin(24*factor,height-25*factor);
            painter.setPen(QPen(Qt::red,factor));
            painter.drawLine(origin,origin+QPoint(18*factor,4*factor));
            painter.setPen(QPen(Qt::green,factor));
            painter.drawLine(origin,origin+QPoint(-13*factor,6*factor));
            painter.setPen(QPen(Qt::blue,factor));
            painter.drawLine(origin,origin+QPoint(0,-17*factor));
        }
        return canvas;
    } catch(const std::bad_alloc&){
        throw Error("E_LIMIT",location,"Cannot allocate the Graph3D output image",
            "Не удалось выделить память для изображения Graph3D");
    } catch(const std::invalid_argument& error){
        throw Error("E_RANGE",location,error.what(),"Не удалось построить проекцию камеры Graph3D");
    }
}

void QtGraphHost::save(std::u16string_view path, SourceLocation location) {
    if(surface_==GraphSurface::abc){save_canvas(rendered_canvas(),path,location);return;}
    if(!plots_.empty())ensure_qt_application(location,"PlotWPF");
    auto canvas=rendered_canvas();
    const auto [x,y,scale,mathematical]=coordinates_;
    // GraphWPF saves its already transformed backing bitmap through the host.
    // In mathematical mode the export transform reflects it across the canvas.
    if(mathematical){
        canvas=canvas.mirrored(false,true);
    }else if(x!=0 || y!=0 || scale!=1){
        auto exported=make_canvas(canvas.width(),canvas.height(),location);
        QPainter painter(&exported);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.translate(x,y);
        painter.scale(scale,scale);
        painter.drawImage(0,0,canvas);
        painter.end();
        canvas=std::move(exported);
    }
    save_canvas(canvas,path,location);
    bitmaps_.remove(QStringView(path).toString());
}

void QtGraphHost::save_canvas(const QImage& canvas,std::u16string_view path,SourceLocation location) const {
    const auto filename=QStringView(path).toString();
    const auto ext=QFileInfo(filename).suffix().toLower();
    QByteArray format="png";
    if(surface_!=GraphSurface::abc && (ext=="jpg" || ext=="bmp" || ext=="gif" || ext=="tiff")) format=ext.toLatin1();
    QSaveFile file(filename);
    if(file.open(QIODevice::WriteOnly)) {
        QImageWriter writer(&file,format);
        if(writer.write(canvas) && file.commit()) return;
    }
    throw Error("E_IO",location,surface_==GraphSurface::abc ? "Cannot save the GraphABC image" : "Cannot save the GraphWPF image",
        surface_==GraphSurface::abc ? "Не удалось сохранить изображение GraphABC" : "Не удалось сохранить изображение GraphWPF");
}

void QtGraphHost::submit(const GraphCommand& command, SourceLocation location) {
    if(command.surface==GraphSurface::abc && surface_!=GraphSurface::abc){abc_surface().submit(command,location);return;}
    using Kind=GraphCommand::Kind;
    switch(command.kind){
    case Kind::canvas_init: {
        if(surface_!=GraphSurface::abc || !valid_abc_size(command.x,command.y) || !valid_abc_size(command.a,command.b))
            throw Error("E_LIMIT",location,"Invalid GraphABC screen buffer size","Недопустимый размер экранного буфера GraphABC");
        image_=make_canvas(static_cast<int>(command.x),static_cast<int>(command.y),location);
        view_width_=static_cast<int>(command.a);view_height_=static_cast<int>(command.b);
        window_.reset();canvas_=nullptr;
        drawing_locked_=center_pending_=false;presented_key_=0;
        coordinates_={};closed_=false;return;
    }
    case Kind::read_pixel: throw Error("E_GRAPHICS",location,"A pixel query is not a drawing command","Запрос пикселя не является командой рисования");
    case Kind::resize:
        if(surface_!=GraphSurface::abc){resize(command.x,command.y,location);return;}
        if(!valid_abc_size(command.x,command.y))
            throw Error("E_LIMIT",location,"Invalid GraphABC window dimensions","Недопустимый размер окна GraphABC");
        // GraphABC retains the screen bitmap, including pixels outside the view.
        view_width_=static_cast<int>(command.x);view_height_=static_cast<int>(command.y);
        presented_key_=0;
        return;
    case Kind::caption:
        ensure_image(location);title_=QStringView(command.text).toString();
        if(window_)window_->setWindowTitle(title_);
        return;
    case Kind::center_window:
        center_pending_=true;
        if(window_){
            if(!drawing_locked_)present();
            else center_window();
        }
        return;
    case Kind::lock_drawing:
        // Freeze the displayed frame. GetPixel and SaveWindow still use image_.
        if(!drawing_locked_)present();
        drawing_locked_=true;
        process_events();
        return;
    case Kind::unlock_drawing:
        drawing_locked_=false;
        [[fallthrough]];
    case Kind::redraw:
    case Kind::full_redraw:
        present();
        process_events();
        return;
    case Kind::process_events:
        if(!drawing_locked_)present();
        process_events();
        return;
    case Kind::turtle:
        ensure_image(location);
        turtle_visible_=command.visible;
        turtle_x_=command.x;
        turtle_y_=command.y;
        turtle_angle_=command.a;
        return;
    case Kind::camera_3d:
        activate_scene(location);
        camera_=command.camera;
        return;
    case Kind::background_3d:
        activate_scene(location);
        background_3d_=command.argb;
        return;
    case Kind::box_3d:
        activate_scene(location);
        solids_.push_back({GraphSolid3D::Kind::box,command.box.center,command.box.size,command.box.argb});
        return;
    case Kind::ellipsoid_3d:
        activate_scene(location);
        solids_.push_back({GraphSolid3D::Kind::ellipsoid,command.ellipsoid.center,
            command.ellipsoid.radii,command.ellipsoid.argb});
        return;
    case Kind::truncated_cone_3d:
    case Kind::triangle_3d:
        activate_scene(location);
        solids_.push_back(command.solid);
        return;
    case Kind::update_solid_3d:
        solids_.at(command.solid_index)=command.solid;
        return;
    case Kind::plot_create:{
        ensure_image(location);
        PlotChart chart;
        chart.series.push_back({{command.vertices.begin(),command.vertices.end()},command.argb,command.width,
            command.marker,command.marker_size});
        plots_.push_back(std::move(chart));
        try {
            auto& target=command.plot_grid ? plot_grids_.at(*command.plot_grid).cells : plot_root_;
            target.push_back({command.chart_index,false,command.grid_margin});
        }catch(...) { plots_.pop_back(); throw; }
        if(title_==QStringLiteral("Графика WPF"))title_=QStringLiteral("PlotWPF");
        return;
    }
    case Kind::plot_grid_create:{
        ensure_image(location);
        const auto index=plot_grids_.size();
        plot_grids_.push_back({command.grid_rows,command.grid_columns,{}});
        try {
            auto& target=command.plot_grid ? plot_grids_.at(*command.plot_grid).cells : plot_root_;
            target.push_back({index,true,0});
        }catch(...) { plot_grids_.pop_back(); throw; }
        if(title_==QStringLiteral("Графика WPF"))title_=QStringLiteral("PlotWPF");
        return;
    }
    case Kind::plot_grid_resize:{
        auto& grid=plot_grids_.at(command.plot_grid.value());
        grid.rows=command.grid_rows;
        grid.columns=command.grid_columns;
        return;
    }
    case Kind::plot_line:
    case Kind::plot_markers:
        plots_.at(command.chart_index).series.push_back({{command.vertices.begin(),command.vertices.end()},command.argb,
            command.width,command.marker,command.marker_size});
        return;
    case Kind::plot_change:
        plots_.at(command.chart_index).series.at(command.series_index).points.assign(
            command.vertices.begin(),command.vertices.end());
        return;
    case Kind::plot_color:
        plots_.at(command.chart_index).series.at(command.series_index).argb=command.argb;
        return;
    case Kind::plot_thickness:
        plots_.at(command.chart_index).series.at(command.series_index).thickness=command.width;
        return;
    case Kind::plot_marker:
        plots_.at(command.chart_index).series.at(command.series_index).marker=command.marker;
        return;
    case Kind::plot_title:
        plots_.at(command.chart_index).title=QStringView(command.text).toString();
        return;
    case Kind::plot_range:
        plots_.at(command.chart_index).range=QRectF(command.x,command.y,command.a,command.b);
        return;
    case Kind::hide_guides_3d:
        activate_scene(location);
        show_guides_3d_=false;
        return;
    case Kind::save_3d:
        activate_scene(location);
        save_canvas(rendered_scene(2,location),command.text,location);
        return;
    case Kind::close:
        closed_=true;
        if(window_)window_->close();
        return;
    default: break;
    }
    ensure_image(location);
    if(command.kind==Kind::save) {save(command.text,location);return;}
    if(command.kind==Kind::clear) {image_.fill(QColor::fromRgba(command.argb));return;}
    if(command.kind==Kind::flood_fill){
        const auto sx=static_cast<int>(command.x),sy=static_cast<int>(command.y);
        if(sx<0 || sy<0 || sx>=image_.width() || sy>=image_.height())
            throw Error("E_BOUNDS",location,"GraphABC fill point is outside the screen buffer",
                "Точка заливки GraphABC находится вне экранного буфера");
        const auto old=image_.pixel(sx,sy),replacement=qPremultiply(command.argb);
        if(old==replacement)return;
        std::vector<QPoint> pending{{sx,sy}};
        while(!pending.empty()){
            const auto point=pending.back();pending.pop_back();
            const auto y=point.y();
            if(image_.pixel(point.x(),y)!=old)continue;
            auto left=point.x();
            while(left>0 && image_.pixel(left-1,y)==old)--left;
            bool above=false,below=false;
            for(auto x=left;x<image_.width() && image_.pixel(x,y)==old;++x){
                image_.setPixel(x,y,replacement);
                if(y>0){
                    const auto match=image_.pixel(x,y-1)==old;
                    if(match && !above)pending.emplace_back(x,y-1);
                    above=match;
                }
                if(y+1<image_.height()){
                    const auto match=image_.pixel(x,y+1)==old;
                    if(match && !below)pending.emplace_back(x,y+1);
                    below=match;
                }
            }
        }
        return;
    }
    if(command.kind==Kind::coordinates){
        coordinates_=command.coordinates;
        image_.fill(Qt::white);
        return;
    }
    if(command.kind==Kind::text_out)ensure_qt_application(location,"GraphWPF");

    QPainter painter(&image_);
    painter.setRenderHint(QPainter::Antialiasing,surface_!=GraphSurface::abc || command.antialias);
    const auto [origin_x,origin_y,scale,mathematical]=coordinates_;
    painter.translate(origin_x,origin_y);
    painter.scale(scale,mathematical ? -scale : scale);
    if(command.stroke && (command.width>0 || (surface_==GraphSurface::abc && command.width==0))) {
        QPen pen(QColor::fromRgba(command.stroke_argb),command.width);
        pen.setCapStyle(command.round_cap ? Qt::RoundCap : Qt::FlatCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
    } else {
        painter.setPen(Qt::NoPen);
    }
    painter.setBrush(command.fill ? QBrush(QColor::fromRgba(command.fill_argb)) : QBrush(Qt::NoBrush));
    switch(command.kind){
    case Kind::text_out: {
        const auto layout=layout_text(command,image_);
        painter.setFont(layout.font);
        painter.setPen(QColor::fromRgba(command.argb));
        painter.setRenderHint(QPainter::TextAntialiasing);
        const auto align=static_cast<int>(command.text_alignment);
        const auto horizontal=(align%3)/2.0,vertical=(align/3)/2.0;
        painter.translate(command.x+std::abs(command.a)*horizontal,
            command.y+std::abs(command.b)*(mathematical ? 1-vertical : vertical));
        painter.rotate(command.start_angle);
        auto left=-layout.size.width*horizontal;
        auto baseline=layout.ascent-layout.size.height*vertical;
        if(mathematical){
            // The original keeps glyphs upright and at the selected point size.
            painter.translate(std::min(command.a,0.0),std::min(command.b,0.0));
            painter.scale(1/scale,-1/scale);
        }else{
            left+=std::min(command.a,0.0);
            baseline+=std::min(command.b,0.0);
        }
        for(const auto& line:layout.lines){
            painter.drawText(QPointF(left,baseline),line);
            baseline+=layout.line_spacing;
        }
        break;
    }
    case Kind::line:
        // A non-smoothed one-pixel GDI+ line covers both endpoints.
        if(surface_==GraphSurface::abc && command.width==1 && !command.antialias){
            auto pen=painter.pen();
            pen.setCapStyle(Qt::SquareCap);
            painter.setPen(pen);
        }
        painter.drawLine(QPointF(command.x,command.y),QPointF(command.a,command.b));
        break;
    case Kind::rectangle:
        painter.drawRect(QRectF(command.x,command.y,command.a,command.b));
        break;
    case Kind::rounded_rectangle: {
        const auto x1=command.x,y1=command.y,x2=command.a,y2=command.b;
        const auto w=command.corner_width,h=command.corner_height;
        const auto xx=std::trunc(w/2),yy=std::trunc(h/2);
        QPainterPath path;
        path.moveTo(x1+xx,y1);
        path.lineTo(x2-xx,y1);
        path.arcTo(QRectF(x2-w-1,y1,w,h),90,-90);
        path.lineTo(x2-1,y1+yy);
        path.arcTo(QRectF(x2-w-1,y2-h-1,w,h),0,-90);
        path.lineTo(x2-xx,y2-1);
        path.arcTo(QRectF(x1,y2-h-1,w,h),-90,-90);
        path.lineTo(x1,y2-yy);
        path.arcTo(QRectF(x1,y1,w,h),180,-90);
        path.closeSubpath();
        painter.drawPath(path);
        break;
    }
    case Kind::ellipse:
        painter.drawEllipse(QPointF(command.x,command.y),command.a,command.b);
        break;
    case Kind::pixel_cells: {
        const auto width=static_cast<int>(command.a),height=static_cast<int>(command.b);
        painter.setPen(Qt::NoPen);
        for(int x=0;x<width;++x){
            for(int y=0;y<height;++y){
                const auto color=command.pixels[static_cast<std::size_t>(y)*width+x];
                painter.setBrush(QColor::fromRgba(color));
                painter.drawRect(QRectF(command.x+x,command.y+y,1,1));
            }
        }
        break;
    }
    case Kind::pixels: {
        const auto width=static_cast<int>(command.a),height=static_cast<int>(command.b);
        const QImage bitmap(reinterpret_cast<const uchar*>(command.pixels.data()),width,height,
            static_cast<qsizetype>(width)*sizeof(std::uint32_t),QImage::Format_ARGB32);
        if(bitmap.isNull())
            throw Error("E_LIMIT",location,"Cannot render the GraphWPF bitmap region",
                "Не удалось отрисовать участок изображения GraphWPF");
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QPointF(command.x,command.y),bitmap);
        break;
    }
    case Kind::image: {
        const auto& bitmap=load_image(command.text,location);
        const auto width=command.scaled ? command.a : bitmap.width();
        const auto height=command.scaled ? command.b : bitmap.height();
        if(width<0 || height<0)
            throw Error("E_RANGE",location,"GraphWPF image dimensions must be nonnegative",
                "Размеры изображения GraphWPF должны быть неотрицательными");
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QRectF(command.x,command.y,width,height),bitmap);
        break;
    }
    case Kind::curve:
    case Kind::closed_curve: {
        const auto vertices=command.vertices;
        const bool closed=command.kind==Kind::closed_curve;
        const auto n=vertices.size();
        if(n<(closed ? 3U : 2U))break;
        const auto point=[&](std::size_t index){return QPointF(vertices[index].x,vertices[index].y);};
        // GDI+ cardinal splines use tension 0.5. A cubic Bezier handle
        // is one third of the tangent. Open paths repeat their end points.
        QPainterPath path(point(0));
        for(std::size_t i=0;i<(closed ? n : n-1);++i){
            const auto a=point(i),b=point((i+1)%n);
            const auto before=point(i ? i-1 : closed ? n-1 : 0);
            const auto after=point(closed ? (i+2)%n : std::min(i+2,n-1));
            path.cubicTo(a+(b-before)/6.0,b-(after-a)/6.0,b);
        }
        if(closed)path.closeSubpath();
        painter.drawPath(path);
        break;
    }
    case Kind::polyline:
    case Kind::polygon: {
        QPolygonF points;
        points.reserve(static_cast<qsizetype>(command.vertices.size()));
        for(const auto& vertex:command.vertices)points.append(QPointF(vertex.x,vertex.y));
        if(command.kind==Kind::polygon)painter.drawPolygon(points,Qt::OddEvenFill);
        else painter.drawPolyline(points);
        break;
    }
    case Kind::arc:
    case Kind::sector: {
        const auto radius=command.a;
        const QRectF bounds(command.x-radius,command.y-radius,2*radius,2*radius);
        if(surface_==GraphSurface::abc){
            const auto start=static_cast<int>(std::lround(std::fmod(command.start_angle,360.0)*16));
            const auto sweep=static_cast<int>(std::lround(std::clamp(command.sweep_angle,-360.0,360.0)*16));
            if(command.kind==Kind::arc)painter.drawArc(bounds,start,sweep);
            else{
                painter.drawPie(bounds,start,sweep);
                if(command.stroke){
                    constexpr auto radians=3.14159265358979323846/180.0;
                    for(const auto angle:{command.start_angle,command.start_angle+command.sweep_angle})
                        painter.drawPoint(QPointF(command.x+radius*std::cos(angle*radians),
                            command.y-radius*std::sin(angle*radians)));
                }
            }
            break;
        }
        QPainterPath path;
        const auto direction=mathematical ? -1 : 1;
        path.arcMoveTo(bounds,direction*command.start_angle);
        path.arcTo(bounds,direction*command.start_angle,direction*command.sweep_angle);
        if(command.kind==Kind::sector){
            path.lineTo(command.x,command.y);
            path.closeSubpath();
        }
        painter.drawPath(path);
        break;
    }
    default:
        throw Error("E_UI",location,"Unknown GraphWPF operation","Неизвестная операция GraphWPF");
    }
}

GraphImageSize QtGraphHost::image_size(std::u16string_view path,SourceLocation location) {
    const auto& image=load_image(path,location);
    return {image.width(),image.height()};
}

GraphImageSize QtGraphHost::window_image(const GraphCommand& command,SourceLocation location){
    if(surface_!=GraphSurface::abc)return abc_surface().window_image(command,location);
    // LoadWindow and FillWindow reopen the file on every call, even if a
    // GraphWPF drawing or an earlier SaveWindow used the same path.
    QImageReader reader(QStringView(command.text).toString());
    const auto check=[&](QSize size){
        if(!valid_abc_size(size.width(),size.height()))
            throw Error("E_LIMIT",location,"Invalid GraphABC image dimensions","Недопустимый размер изображения GraphABC");
    };
    const auto size=reader.size();
    if(size.isValid())check(size);
    const auto bitmap=reader.read();
    if(bitmap.isNull()){
        const auto detail=reader.errorString().toStdString();
        throw Error("E_IO",location,"Cannot read the GraphABC image ("+detail+")",
            "Не удалось прочитать изображение GraphABC ("+detail+")");
    }
    check(bitmap.size());
    ensure_image(location);
    QPainter painter(&image_);
    if(command.fill){
        painter.fillRect(0,0,view_width_,view_height_,QBrush(bitmap));
    }else{
        painter.drawImage(0,0,bitmap);
        view_width_=bitmap.width();view_height_=bitmap.height();
    }
    return {bitmap.width(),bitmap.height()};
}

GraphTextMetrics QtGraphHost::text_metrics(const GraphCommand& command,SourceLocation location){
    if(command.surface==GraphSurface::abc && surface_!=GraphSurface::abc)return abc_surface().text_metrics(command,location);
    ensure_qt_application(location,"GraphWPF");
    ensure_image(location);
    return layout_text(command,image_).size;
}

GraphImageSize QtGraphHost::screen_size(SourceLocation location){
    ensure_qt_application(location,"GraphABC");
    const auto* screen=QGuiApplication::primaryScreen();
    if(!screen)throw Error("E_GRAPHICS",location,"No screen is available for GraphABC","Для GraphABC недоступен экран");
    const auto size=screen->geometry().size();return {size.width(),size.height()};
}

std::uint32_t QtGraphHost::pixel(const GraphCommand& command,SourceLocation location){
    if(command.surface==GraphSurface::abc && surface_!=GraphSurface::abc)return abc_surface().pixel(command,location);
    ensure_image(location);
    if(!std::isfinite(command.x) || !std::isfinite(command.y) || command.x<0 || command.y<0
        || command.x>=image_.width() || command.y>=image_.height())
        throw Error("E_BOUNDS",location,"Pixel coordinates are outside the image","Координаты пикселя выходят за границы изображения");
    return image_.pixelColor(static_cast<int>(command.x),static_cast<int>(command.y)).rgba();
}

void QtGraphHost::center_window(){
    const auto* screen=QGuiApplication::primaryScreen();
    if(!screen)return;
    window_->move(screen->geometry().center()-QRect(QPoint(),window_->frameGeometry().size()).center());
    center_pending_=false;
}

void QtGraphHost::present(){
    if(closed_ || image_.isNull())return;
    if(!window_){
        ensure_qt_application({},surface_==GraphSurface::abc ? "GraphABC" : "GraphWPF");
        window_=std::make_unique<QDialog>();
        window_->setWindowTitle(title_);
        auto* layout=new QVBoxLayout(window_.get());
        layout->setContentsMargins(0,0,0,0);
        canvas_=new QLabel(window_.get());
        layout->addWidget(canvas_);
        QObject::connect(window_.get(),&QDialog::finished,window_.get(),[this]{closed_=true;});
    }
    if(surface_!=GraphSurface::abc || presented_key_!=image_.cacheKey()){
        const auto frame=scene_active_ ? rendered_scene(1,{}) : rendered_canvas();
        canvas_->setPixmap(QPixmap::fromImage(frame));
        if(surface_==GraphSurface::abc)window_->resize(frame.size());
        presented_key_=image_.cacheKey();
    }
    if(!window_->isVisible())window_->show();
    if(center_pending_)center_window();
}

void QtGraphHost::process_events(){
    if(!window_)return;
    QCoreApplication::processEvents();
    // Closing a live GraphABC window has the same exit status as CloseWindow.
    if(closed_)throw ProgramTermination{-1};
}

void QtGraphHost::show() {
    if(closed_)return;
    std::vector<QtGraphHost*> surfaces;
    if(!image_.isNull())surfaces.push_back(this);
    if(abc_ && !abc_->closed_ && !abc_->image_.isNull())surfaces.push_back(abc_.get());
    if(surfaces.empty())return;
    ensure_qt_application({},plots_.empty() ? "GraphWPF" : "PlotWPF");
    std::cout.flush();
    QEventLoop loop;std::size_t remaining=0;
    for(auto* surface:surfaces){
        if(!surface->drawing_locked_)surface->present();
        if(!surface->window_ || surface->closed_)continue;
        ++remaining;
        QObject::connect(surface->window_.get(),&QDialog::finished,&loop,[&](int){if(!--remaining)loop.quit();});
    }
    if(remaining)loop.exec();
}

} // namespace abc

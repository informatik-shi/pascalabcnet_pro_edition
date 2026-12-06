#include "qt_graph_host.hpp"
#include "message_dialog.hpp"

#include <QDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QSaveFile>
#include <QVBoxLayout>
#include <cmath>
#include <iostream>

namespace abc {
namespace {

constexpr int canvas_side_limit=4096;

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

void QtGraphHost::save(std::u16string_view path, SourceLocation location) const {
    const auto filename=QStringView(path).toString();
    const auto ext=QFileInfo(filename).suffix().toLower();
    QByteArray format="png";
    if(ext=="jpg" || ext=="bmp" || ext=="gif" || ext=="tiff") format=ext.toLatin1();
    QSaveFile file(filename);
    if(file.open(QIODevice::WriteOnly)) {
        QImageWriter writer(&file,format);
        if(writer.write(rendered_canvas()) && file.commit()) return;
    }
    throw Error("E_IO",location,"Cannot save the GraphWPF image",
        "Не удалось сохранить изображение GraphWPF");
}

void QtGraphHost::submit(const GraphCommand& command, SourceLocation location) {
    using Kind=GraphCommand::Kind;
    switch(command.kind){
    case Kind::resize: resize(command.x,command.y,location); return;
    case Kind::caption: ensure_image(location); title_=QStringView(command.text).toString(); return;
    case Kind::turtle:
        ensure_image(location);
        turtle_visible_=command.visible;
        turtle_x_=command.x;
        turtle_y_=command.y;
        turtle_angle_=command.a;
        return;
    case Kind::close: closed_=true; return;
    default: break;
    }
    ensure_image(location);
    if(command.kind==Kind::save) {save(command.text,location);return;}
    if(command.kind==Kind::clear) {image_.fill(QColor::fromRgba(command.argb));return;}

    QPainter painter(&image_);
    painter.setRenderHint(QPainter::Antialiasing);
    if(command.stroke && command.width>0) {
        QPen pen(QColor::fromRgba(command.stroke_argb),command.width);
        pen.setCapStyle(command.round_cap ? Qt::RoundCap : Qt::FlatCap);
        pen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(pen);
    } else {
        painter.setPen(Qt::NoPen);
    }
    painter.setBrush(command.fill ? QBrush(QColor::fromRgba(command.fill_argb)) : QBrush(Qt::NoBrush));
    switch(command.kind){
    case Kind::line:
        painter.drawLine(QPointF(command.x,command.y),QPointF(command.a,command.b));
        break;
    case Kind::rectangle:
        painter.drawRect(QRectF(command.x,command.y,command.a,command.b));
        break;
    case Kind::ellipse:
        painter.drawEllipse(QPointF(command.x,command.y),command.a,command.b);
        break;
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
        QPainterPath path;
        path.arcMoveTo(bounds,command.start_angle);
        path.arcTo(bounds,command.start_angle,command.sweep_angle);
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

void QtGraphHost::show() {
    if(closed_ || image_.isNull()) return;
    ensure_qt_application({},"GraphWPF");
    std::cout.flush();
    QDialog window;
    window.setWindowTitle(title_);
    auto* layout=new QVBoxLayout(&window);
    layout->setContentsMargins(0,0,0,0);
    auto* canvas=new QLabel(&window);
    canvas->setPixmap(QPixmap::fromImage(rendered_canvas()));
    layout->addWidget(canvas);
    window.exec();
}

} // namespace abc

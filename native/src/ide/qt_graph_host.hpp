#pragma once

#include "abc/core.hpp"
#include "abc/graph_command.hpp"
#include <QHash>
#include <QImage>
#include <QString>

namespace abc {

class QtGraphHost {
public:
    void submit(const GraphCommand& command, SourceLocation location);
    void show();

private:
    void ensure_image(SourceLocation location);
    void resize(double width, double height, SourceLocation location);
    void save(std::u16string_view path, SourceLocation location) const;

    QImage rendered_canvas() const;
    const QImage& load_image(std::u16string_view path,SourceLocation location);

    QImage image_;
    QHash<QString,QImage> bitmaps_;
    QString title_=QStringLiteral("Графика WPF");
    bool closed_=false;
    bool turtle_visible_=false;
    double turtle_x_=0, turtle_y_=0, turtle_angle_=0;
};

} // namespace abc

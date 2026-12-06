#pragma once

#include "abc/core.hpp"
#include "abc/graph_command.hpp"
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

    QImage image_;
    QString title_=QStringLiteral("Графика WPF");
    bool closed_=false;
};

} // namespace abc

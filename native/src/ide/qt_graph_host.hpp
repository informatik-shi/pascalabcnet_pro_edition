#pragma once

#include "abc/core.hpp"
#include "abc/graph_command.hpp"
#include "qt_plot_chart.hpp"
#include <QHash>
#include <QImage>
#include <QDialog>
#include <QLabel>
#include <QString>
#include <vector>
#include <memory>

namespace abc {

class QtGraphHost {
public:
    explicit QtGraphHost(GraphSurface surface=GraphSurface::wpf):surface_(surface){}
    void submit(const GraphCommand& command, SourceLocation location);
    GraphTextMetrics text_metrics(const GraphCommand& command,SourceLocation location);
    GraphImageSize image_size(std::u16string_view path,SourceLocation location);
    GraphImageSize window_image(const GraphCommand& command,SourceLocation location);
    GraphImageSize screen_size(SourceLocation location);
    std::uint32_t pixel(const GraphCommand&,SourceLocation);
    void show();

private:
    QtGraphHost& abc_surface();
    void ensure_image(SourceLocation location);
    void resize(double width, double height, SourceLocation location);
    void save(std::u16string_view path, SourceLocation location);
    void save_canvas(const QImage& canvas,std::u16string_view path,SourceLocation location) const;
    void activate_scene(SourceLocation location);
    QImage rendered_scene(int factor,SourceLocation location) const;

    QImage rendered_canvas() const;
    void present();
    void process_events();
    void center_window();
    const QImage& load_image(std::u16string_view path,SourceLocation location);

    QImage image_;
    QHash<QString,QImage> bitmaps_;
    std::vector<GraphSolid3D> solids_;
    std::vector<PlotChart> plots_;
    std::vector<PlotGrid> plot_grids_;
    std::vector<PlotCell> plot_root_;
    GraphCoordinateTransform coordinates_;
    GraphCamera camera_;
    std::uint32_t background_3d_=0xffffffff;
    bool scene_active_=false;
    bool show_guides_3d_=true;
    QString title_=QStringLiteral("Графика WPF");
    bool closed_=false;
    bool turtle_visible_=false;
    double turtle_x_=0, turtle_y_=0, turtle_angle_=0;
    GraphSurface surface_=GraphSurface::wpf;
    std::unique_ptr<QtGraphHost> abc_;
    int view_width_=640,view_height_=480;
    std::unique_ptr<QDialog> window_;
    QLabel* canvas_=nullptr;
    bool drawing_locked_=false,center_pending_=false;
    qint64 presented_key_=0;
};

} // namespace abc

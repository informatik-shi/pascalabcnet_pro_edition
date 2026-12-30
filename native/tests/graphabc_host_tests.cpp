#include "ide/qt_graph_host.hpp"
#include <QApplication>
#include <QDialog>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>

int main(int argc,char** argv){
    QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);
    abc::QtGraphHost host;
    abc::GraphCommand wpf{abc::GraphCommand::Kind::resize};wpf.x=80;wpf.y=60;host.submit(wpf,{});
    abc::GraphCommand drawing{abc::GraphCommand::Kind::canvas_init};drawing.surface=abc::GraphSurface::abc;
    drawing.x=800;drawing.y=600;drawing.a=640;drawing.b=480;host.submit(drawing,{});
    QTemporaryDir directory;
    if(!directory.isValid())return 1;
    const auto path=directory.filePath("image.png");
    const auto filename=path.toStdU16String();
    abc::GraphCommand load{abc::GraphCommand::Kind::image};load.surface=abc::GraphSurface::abc;load.text=filename;
    const auto fails=[&]{
        try{host.window_image(load,{});}
        catch(const abc::Error& error){return error.code=="E_IO" && !error.russian.empty();}
        return false;
    };
    if(!fails()){std::cerr<<"Missing GraphABC image accepted\n";return 1;}
    {
        QFile corrupt(path);
        if(!corrupt.open(QIODevice::WriteOnly) || corrupt.write("invalid")!=7)return 1;
    }
    if(!fails()){std::cerr<<"Corrupt GraphABC image accepted\n";return 1;}
    abc::GraphCommand save{abc::GraphCommand::Kind::save};save.surface=abc::GraphSurface::abc;save.text=filename;
    host.submit(save,{});
    if(QImage(path).size()!=QSize(640,480)){std::cerr<<"Failed load resized the view\n";return 1;}
    QImage tile(10,8,QImage::Format_ARGB32);
    tile.fill(Qt::transparent);tile.setPixelColor(2,3,QColor(255,0,0,128));
    if(!tile.save(path))return 1;
    load.fill=true;host.window_image(load,{});
    host.submit(save,{});
    const QImage pattern(path);
    if(pattern.size()!=QSize(640,480) || pattern.pixelColor(0,0)!=Qt::white
        || pattern.pixelColor(632,475)!=QColor(255,127,127)){std::cerr<<"Alpha tiling differs\n";return 1;}
    abc::GraphCommand resize{abc::GraphCommand::Kind::resize};resize.surface=abc::GraphSurface::abc;
    resize.x=900;resize.y=700;host.submit(resize,{});host.submit(save,{});
    const QImage cropped(path);
    if(cropped.size()!=QSize(800,600) || cropped.pixelColor(642,483)!=Qt::white){
        std::cerr<<"Window bitmap or tiling exceeded its bounds\n";return 1;
    }
    resize.x=321;resize.y=201;host.submit(resize,{});
    auto caption=abc::GraphCommand{abc::GraphCommand::Kind::caption};caption.surface=abc::GraphSurface::abc;caption.text=u"Ночной холст";host.submit(caption,{});
    unsigned windows=0;bool graphabc=false,wpf_window=false,timed_out=false;
    const auto close=[&]{for(auto* widget:app.topLevelWidgets())if(auto* dialog=qobject_cast<QDialog*>(widget))dialog->close();};
    QTimer::singleShot(30,&app,[&]{for(auto* widget:app.topLevelWidgets())if(auto* dialog=qobject_cast<QDialog*>(widget);dialog && dialog->isVisible()){
        ++windows;graphabc|=dialog->windowTitle()==QString::fromUtf8("Ночной холст");wpf_window|=dialog->windowTitle()==QString::fromUtf8("Графика WPF");
    }close();});
    QTimer::singleShot(3000,&app,[&]{timed_out=true;close();});
    host.show();
    if(timed_out || windows!=2 || !graphabc || !wpf_window){std::cerr<<"Independent drawing windows were not shown together\n";return 1;}
    std::cout<<"Independent GraphABC and WPF windows opened and closed together\n";return 0;
}

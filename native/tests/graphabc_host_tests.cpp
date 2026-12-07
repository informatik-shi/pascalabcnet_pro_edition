#include "ide/qt_graph_host.hpp"
#include <QApplication>
#include <QDialog>
#include <QTimer>
#include <iostream>

int main(int argc,char** argv){
    QApplication app(argc,argv);app.setQuitOnLastWindowClosed(false);
    abc::QtGraphHost host;
    abc::GraphCommand wpf{abc::GraphCommand::Kind::resize};wpf.x=80;wpf.y=60;host.submit(wpf,{});
    abc::GraphCommand drawing{abc::GraphCommand::Kind::canvas_init};drawing.surface=abc::GraphSurface::abc;
    drawing.x=800;drawing.y=600;drawing.a=640;drawing.b=480;host.submit(drawing,{});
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

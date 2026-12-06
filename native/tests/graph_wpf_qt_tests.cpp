#include <QCoreApplication>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>

#include <iostream>

bool turtle_images(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="400|300\n175|85|5\n102|229|81\n"){
        std::cerr<<"TurtleWPF coordinates or color sequence differ\n"<<output.constData();
        return false;
    }
    const QImage hidden(directory.filePath("turtle-hidden.png"));
    const QImage visible(directory.filePath("turtle-visible.png"));
    if(hidden.size()!=QSize(240,160) || visible.size()!=hidden.size()){
        std::cerr<<"TurtleWPF image has incorrect dimensions\n";
        return false;
    }
    const QColor blue(Qt::blue),white(Qt::white);
    if(hidden.pixelColor(40,55)!=blue || hidden.pixelColor(80,40)!=blue ||
        hidden.pixelColor(105,60)!=blue || hidden.pixelColor(100,85)!=blue ||
        hidden.pixelColor(120,83)!=white || hidden.pixelColor(150,85)!=white ||
        hidden.pixelColor(175,85)!=white){
        std::cerr<<"TurtleWPF trail color or coordinates differ\n";
        return false;
    }
    QRect sprite;
    for(int y=0;y<hidden.height();++y){
        for(int x=0;x<hidden.width();++x){
            if(hidden.pixel(x,y)!=visible.pixel(x,y))sprite|=QRect(x,y,1,1);
        }
    }
    // The WPF sprite's nontransparent pixels occupy (163,75) through (186,94).
    if(sprite.isEmpty() || !QRect(161,73,28,24).contains(sprite) || sprite.width()<20 || sprite.height()<16){
        std::cerr<<"TurtleWPF sprite placement differs\n";
        return false;
    }
    return true;
}

int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    const auto args=app.arguments();
    const bool pen=args.size()==4 && args[3]=="pen";
    const bool turtle=args.size()==4 && args[3]=="turtle";
    if(args.size()!=3 && !pen && !turtle)return 1;
    QTemporaryDir directory;
    if(!directory.isValid())return 1;
    QProcess runner;
    runner.setWorkingDirectory(directory.path());
    auto environment=QProcessEnvironment::systemEnvironment();
    environment.insert("QT_QPA_PLATFORM","offscreen");
    environment.insert("ABC_NATIVE_LOG_DIR",directory.filePath("logs"));
    runner.setProcessEnvironment(environment);
    runner.start(args[1],{"run",args[2]});
    if(!runner.waitForFinished(10000)){
        runner.kill();
        runner.waitForFinished();
        std::cerr<<"GraphWPF image program did not exit\n";
        return 1;
    }
    if(runner.exitStatus()!=QProcess::NormalExit || runner.exitCode()!=0){
        std::cerr<<runner.readAllStandardError().constData()<<'\n';
        return 1;
    }
    if(turtle)return turtle_images(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    const QImage image(directory.filePath("graph-wpf.png"));
    if(image.size()!=QSize(240,160)){
        std::cerr<<"GraphWPF image has incorrect dimensions\n";
        return 1;
    }
    if(pen){
        const auto output=runner.readAllStandardOutput().replace("\r","");
        if(output!="120|40|5|True\n128|255\n"){
            std::cerr<<"GraphWPF pen state differs\n"<<output.constData();
            return 1;
        }
        const QColor purple(128,0,128);
        const bool match=image.pixelColor(10,10)==QColor(Qt::white) &&
            image.pixelColor(30,40)==purple && image.pixelColor(70,40)==purple &&
            image.pixelColor(95,55)==purple && image.pixelColor(120,53)==purple &&
            image.pixelColor(145,55)==purple && image.pixelColor(175,50)==QColor(255,215,0);
        if(!match)std::cerr<<"GraphWPF pen or brush pixels differ\n";
        return match ? 0 : 1;
    }
    const auto line=image.pixelColor(50,12);
    const bool match=image.pixelColor(1,1)==QColor(Qt::white) &&
        image.pixelColor(30,30)==QColor(34,139,34) &&
        image.pixelColor(60,110)==QColor(Qt::red) &&
        image.pixelColor(170,110)==QColor(Qt::white) &&
        image.pixelColor(130,25).lightness()<220 &&
        image.pixelColor(193,110).lightness()<220 &&
        line.blue()==255 && line.red()<220 && line.green()<220;
    if(!match)std::cerr<<"GraphWPF rendered geometry or fill colors differ\n";
    return match ? 0 : 1;
}

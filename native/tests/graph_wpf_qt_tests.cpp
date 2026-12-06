#include <QCoreApplication>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>

#include <iostream>

int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    const auto args=app.arguments();
    const bool pen=args.size()==4 && args[3]=="pen";
    if(args.size()!=3 && !pen)return 1;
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

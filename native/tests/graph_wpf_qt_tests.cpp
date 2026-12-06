#include <QCoreApplication>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>

#include <iostream>

int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    if(app.arguments().size()!=3)return 1;
    QTemporaryDir directory;
    if(!directory.isValid())return 1;
    QProcess runner;
    runner.setWorkingDirectory(directory.path());
    auto environment=QProcessEnvironment::systemEnvironment();
    environment.insert("QT_QPA_PLATFORM","offscreen");
    environment.insert("ABC_NATIVE_LOG_DIR",directory.filePath("logs"));
    runner.setProcessEnvironment(environment);
    runner.start(app.arguments()[1],{"run",app.arguments()[2]});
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

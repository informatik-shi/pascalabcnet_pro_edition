#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>
#include <algorithm>
#include <iostream>

namespace {
bool pixel(const QImage& image,int x,int y,QColor color){
    if(image.pixelColor(x,y)==color)return true;
    std::cerr<<"GraphABC pixel differs at "<<x<<','<<y<<": "<<image.pixelColor(x,y).name().toStdString()<<'\n';return false;
}
bool png(const QString& path){QFile file(path);return file.open(QIODevice::ReadOnly) && file.read(8)==QByteArray::fromHex("89504e470d0a1a0a");}
// Non-antialiased GDI+ and Qt strokes can land on adjacent pixels. Compare
// the whole view in both directions so extra marks and missing marks both fail.
bool matches_reference(const QImage& image,const QImage& reference,QSize expected_size,bool allow_adjacent){
    if(reference.size()!=expected_size || image.size()!=reference.size()){
        std::cerr<<"Missing or incorrectly sized GraphABC image\n";return false;
    }
    const auto nearby=[](const QImage& target,int x,int y,QRgb color){
        for(int j=std::max(0,y-1);j<=std::min(target.height()-1,y+1);++j)
            for(int i=std::max(0,x-1);i<=std::min(target.width()-1,x+1);++i)
                if(target.pixel(i,j)==color)return true;
        return false;
    };
    int differing=0,unmatched=0;
    for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x){
        const auto actual=image.pixel(x,y),expected=reference.pixel(x,y);
        if(actual==expected)continue;
        ++differing;
        if(allow_adjacent && nearby(image,x,y,expected) && nearby(reference,x,y,actual))continue;
        if(++unmatched<=5)std::cerr<<"Unmatched GraphABC pixel at "<<x<<','<<y<<'\n';
    }
    std::cout<<differing<<" different pixels, "<<unmatched<<" outside tolerance\n";
    return unmatched==0;
}
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);const auto arguments=app.arguments();
    if(arguments.size()!=4)return 2;
    QTemporaryDir directory;if(!directory.isValid())return 2;
    QProcess runner;runner.setWorkingDirectory(directory.path());runner.setProgram(arguments[1]);
    runner.setArguments({"run",arguments[2]});runner.start();
    if(!runner.waitForStarted(10000) || !runner.waitForFinished(30000)){runner.kill();runner.waitForFinished();std::cerr<<"GraphABC runner timed out\n";return 1;}
    if(runner.exitStatus()!=QProcess::NormalExit || (runner.exitCode()!=-1 && runner.exitCode()!=255)){
        std::cerr<<"GraphABC CloseWindow exit differs: "<<runner.exitCode()<<'\n'<<runner.readAllStandardError().constData();return 1;
    }
    auto expected_path=arguments[2];expected_path.chop(4);expected_path+=".out";QFile expected(expected_path);
    if(!expected.open(QIODevice::ReadOnly) || runner.readAllStandardOutput().replace("\r","")!=expected.readAll().replace("\r","")){
        std::cerr<<"GraphABC output differs from original\n";return 1;
    }
    const auto profile=arguments[3];
    if(profile=="pixels"){
        const auto first=directory.filePath("graphabc-pixels.jpg"),second=directory.filePath("graphabc-pixels-image");
        const QImage image(first),other(second);
        if(!png(first) || !png(second) || image.size()!=QSize(640,480) || image!=other){std::cerr<<"GraphABC PNG format/crop differs\n";return 1;}
        if(!pixel(image,1,1,QColor(95,159,63)) || !pixel(image,0,0,QColor(127,255,127)) || !pixel(image,639,479,QColor(127,255,127)))return 1;
    }else if(profile=="values"){
        const QImage image(directory.filePath("graphabc-saved.png"));
        if(image.size()!=QSize(640,480) || !pixel(image,10,11,Qt::red) || !pixel(image,0,0,Qt::black))return 1;
    }else if(profile=="pen"){
        // This profile checks independent pen positions without drawing an image.
    }else if(profile=="lines"){
        const QImage image(directory.filePath("graphabc-lines.png"));
        if(!png(directory.filePath("graphabc-lines.png")) || image.size()!=QSize(640,480))return 1;
        if(!pixel(image,15,10,Qt::red) || !pixel(image,20,15,Qt::blue) || !pixel(image,25,15,Qt::white))return 1;
    }else if(profile=="line-overloads"){
        const QImage image(directory.filePath("graphabc-line-overloads.png"));
        if(!png(directory.filePath("graphabc-line-overloads.png")) || image.size()!=QSize(640,480))return 1;
        if(!pixel(image,15,10,Qt::red) || !pixel(image,15,20,Qt::blue)
            || !pixel(image,15,30,Qt::red) || !pixel(image,15,40,Qt::darkGreen)
            || !pixel(image,25,15,Qt::white))return 1;
    }else if(profile=="draw-rectangle"){
        const auto path=directory.filePath("graphabc-draw-rectangle.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        if(!pixel(image,10,15,Qt::red) || !pixel(image,19,15,Qt::red) || !pixel(image,20,15,Qt::white)
            || !pixel(image,30,35,Qt::red) || !pixel(image,39,35,Qt::red) || !pixel(image,40,35,Qt::white)
            || !pixel(image,15,15,Qt::white))return 1;
    }else if(profile=="draw-ellipses"){
        const auto path=directory.filePath("graphabc-draw-ellipses.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(10,20),QPoint(20,10),QPoint(30,20),QPoint(20,30),
            QPoint(50,20),QPoint(60,10),QPoint(70,20),QPoint(60,30),
            QPoint(89,20),QPoint(99,10),QPoint(109,20),QPoint(99,30)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(20,20),QPoint(31,20),QPoint(60,20),QPoint(71,20),QPoint(99,20),QPoint(110,20)})
            if(!pixel(image,point.x(),point.y(),Qt::white))return 1;
    }else if(profile=="brush-fills"){
        const auto path=directory.filePath("graphabc-brush-fills.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(5,5),QPoint(14,14)})
            if(!pixel(image,point.x(),point.y(),Qt::white))return 1;
        for(const auto point:{QPoint(4,5),QPoint(15,5),QPoint(29,15),QPoint(40,15),QPoint(49,15),QPoint(60,15)})
            if(!pixel(image,point.x(),point.y(),Qt::blue))return 1;
        for(const auto point:{QPoint(30,10),QPoint(39,19),QPoint(50,10),QPoint(59,19)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(80,20),QPoint(110,20)})
            if(!pixel(image,point.x(),point.y(),Qt::darkGreen))return 1;
    }else if(profile=="combined-shapes"){
        const auto path=directory.filePath("graphabc-combined-shapes.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(10,10),QPoint(30,20),QPoint(10,30),QPoint(20,30),
            QPoint(50,20),QPoint(60,10),QPoint(70,20),QPoint(60,30),
            QPoint(100,10),QPoint(90,20),QPoint(110,20),QPoint(100,30)})
            if(!pixel(image,point.x(),point.y(),Qt::blue))return 1;
        for(const auto point:{QPoint(11,11),QPoint(20,20),QPoint(60,20),QPoint(100,20)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(31,20),QPoint(20,31),QPoint(71,20),QPoint(111,20)})
            if(!pixel(image,point.x(),point.y(),Qt::white))return 1;
    }else if(profile=="angular-shapes"){
        const auto path=directory.filePath("graphabc-angular-shapes.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(20,10),QPoint(30,20),QPoint(100,10),QPoint(100,15),
            QPoint(110,20),QPoint(105,20),QPoint(140,10),QPoint(140,15),QPoint(150,20),QPoint(145,20)})
            if(!pixel(image,point.x(),point.y(),Qt::blue))return 1;
        for(const auto point:{QPoint(60,12),QPoint(65,15),QPoint(68,18),QPoint(145,15)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(20,20),QPoint(10,20),QPoint(20,30),QPoint(60,20),
            QPoint(70,20),QPoint(105,15),QPoint(140,30)})
            if(!pixel(image,point.x(),point.y(),Qt::white))return 1;
    }else if(profile=="rounded-rects"){
        const auto path=directory.filePath("graphabc-rounded-rects.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(16,10),QPoint(49,20),QPoint(20,39),QPoint(10,20),
            QPoint(136,10),QPoint(130,20),QPoint(169,20),QPoint(140,39)})
            if(!pixel(image,point.x(),point.y(),Qt::blue))return 1;
        for(const auto point:{QPoint(78,10),QPoint(70,20),QPoint(90,20),QPoint(108,20),QPoint(90,38),
            QPoint(140,20),QPoint(160,20)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(20,20),QPoint(10,10),QPoint(50,20),QPoint(20,40),
            QPoint(70,10),QPoint(110,20),QPoint(90,39),QPoint(130,10),QPoint(170,20)})
            if(!pixel(image,point.x(),point.y(),Qt::white))return 1;
    }else if(profile=="flood-fill"){
        const auto path=directory.filePath("graphabc-flood-fill.png");const QImage image(path);
        if(!png(path) || image.size()!=QSize(640,480))return 1;
        for(const auto point:{QPoint(0,0),QPoint(9,20),QPoint(30,20),QPoint(100,50),QPoint(639,479)})
            if(!pixel(image,point.x(),point.y(),Qt::darkGreen))return 1;
        for(const auto point:{QPoint(20,20),QPoint(11,11),QPoint(28,28)})
            if(!pixel(image,point.x(),point.y(),Qt::red))return 1;
        for(const auto point:{QPoint(10,20),QPoint(20,10),QPoint(29,20)})
            if(!pixel(image,point.x(),point.y(),Qt::blue))return 1;
    }else if(profile=="frames"){
        const auto reference=QFileInfo(arguments[2]).dir().filePath("../reference/graph-abc-frames/");
        for(const auto& item:{"locked.png","graphabc-frames.png"}){
            const auto path=directory.filePath(item);
            const auto original=reference+(QString(item)=="locked.png" ? "locked.png" : "original.png");
            if(!png(path) || !matches_reference(QImage(path),QImage(original),QSize(320,210),false))return 1;
        }
    }else if(profile=="paths" || profile=="curves" || profile=="viewport" || profile=="members"){
        const auto path=directory.filePath("graphabc-"+profile+".png");
        const auto original=QFileInfo(arguments[2]).dir().filePath("../reference/graph-abc-"+profile+"/original.png");
        const QImage image(path);
        const QImage reference(original);
        const auto expected_size=profile=="viewport" ? QSize(573,359) : profile=="members" ? QSize(540,372) : QSize(640,480);
        if(!png(path) || !matches_reference(image,reference,expected_size,profile=="curves"))return 1;
        if(profile=="members"){
            if(!pixel(image,20,15,Qt::blue) || !pixel(image,431,266,Qt::blue)
                || !pixel(image,450,305,Qt::red) || !pixel(image,500,340,Qt::white))return 1;
        }else if(profile=="viewport"){
            const QImage tile(directory.filePath("tile.png"));
            if(tile.size()!=QSize(272,165) || !pixel(tile,11,12,Qt::black) || !pixel(image,572,358,Qt::green))return 1;
            for(int y=12;y<359;y+=165)for(int x=11;x<573;x+=272)
                if(!pixel(image,x,y,Qt::black))return 1;
        }else if(profile=="paths"){
            if(!pixel(image,10,20,Qt::white) || !pixel(image,60,20,Qt::blue)
                || !pixel(image,125,20,Qt::red) || !pixel(image,175,20,Qt::red)
                || !pixel(image,190,20,Qt::blue) || !pixel(image,210,20,Qt::blue)
                || !pixel(image,30,65,Qt::red) || !pixel(image,15,80,Qt::white))return 1;
        }else{
            if(!pixel(image,50,20,Qt::blue) || !pixel(image,160,15,Qt::blue)
                || !pixel(image,160,40,Qt::white) || !pixel(image,208,40,Qt::red)
                || !pixel(image,300,15,Qt::blue) || !pixel(image,300,40,Qt::red)
                || !pixel(image,65,90,Qt::blue))return 1;
        }
    }else if(profile=="title"){
        const QImage image(directory.filePath("graphabc-title.png"));
        if(image.size()!=QSize(640,480) || !pixel(image,0,0,Qt::white))return 1;
    }else if(profile=="mixed"){
        const QImage drawing(directory.filePath("graphabc-mixed-abc.png")),wpf(directory.filePath("graphabc-mixed-wpf.png"));
        if(drawing.size()!=QSize(640,480) || wpf.size()!=QSize(80,60))return 1;
        if(!pixel(drawing,1,1,Qt::red) || !pixel(drawing,10,10,Qt::white) || !pixel(wpf,0,0,Qt::blue) || !pixel(wpf,10,10,Qt::green))return 1;
    }else return 2;
    std::cout<<"GraphABC source output and "<<profile.toStdString()<<" PNG profile passed\n";return 0;
}

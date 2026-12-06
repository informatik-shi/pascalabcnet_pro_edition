#include <QCoreApplication>
#include <QImage>
#include <QProcess>
#include <QTemporaryDir>

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <span>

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

bool arc_image(const QTemporaryDir& directory){
    const QImage image(directory.filePath("graph-wpf-arcs.png"));
    if(image.size()!=QSize(240,160)){
        std::cerr<<"GraphWPF arc image has incorrect dimensions\n";
        return false;
    }
    struct Pixel {
        int x,y;
        QColor color;
    };
    const QColor white(Qt::white),purple(128,0,128),red(Qt::red);
    const Pixel reference[]{
        {10,10,white}, {48,55,white}, {66,37,Qt::blue}, {66,73,white},
        {135,43,QColor(50,205,50)}, {106,40,white}, {178,55,purple},
        {174,72,purple}, {181,65,white}, {45,108,QColor(255,215,0)},
        {60,110,white}, {125,115,red}, {111,111,red}, {146,116,red},
        {207,108,QColor(135,206,235)}, {204,126,white},
    };
    for(const auto& pixel:reference){
        if(image.pixelColor(pixel.x,pixel.y)==pixel.color)continue;
        std::cerr<<"GraphWPF arc image differs at "<<pixel.x<<','<<pixel.y<<'\n';
        return false;
    }
    return true;
}

bool point_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="25|28|110|3\n3\n"){
        std::cerr<<"GraphWPF point fields or evaluation counts differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph-wpf-points.png"));
    if(image.size()!=QSize(240,160)){
        std::cerr<<"GraphWPF point image has incorrect dimensions\n";
        return false;
    }
    const bool match=image.pixelColor(15,15)==QColor(Qt::white) &&
        image.pixelColor(35,28)==QColor(128,0,128) &&
        image.pixelColor(50,74)==QColor(255,165,0) &&
        image.pixelColor(120,74)==QColor(34,139,34) &&
        image.pixelColor(207,96)==QColor(Qt::blue) &&
        image.pixelColor(207,129)==QColor(Qt::white);
    if(!match)std::cerr<<"GraphWPF point image geometry or colors differ\n";
    return match;
}

bool polygon_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="5\n"){
        std::cerr<<"GraphWPF point arrays were evaluated an unexpected number of times\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph-wpf-polygons.png"));
    if(image.size()!=QSize(240,160)){
        std::cerr<<"GraphWPF polygon image has incorrect dimensions\n";
        return false;
    }
    const QColor white(Qt::white),purple(128,0,128);
    const bool match=image.pixelColor(42,35)==QColor(Qt::blue) &&
        image.pixelColor(50,50)==white && image.pixelColor(34,57)==white &&
        image.pixelColor(115,35)==purple && image.pixelColor(119,52)==QColor(255,215,0) &&
        image.pixelColor(190,35)==QColor(Qt::red) && image.pixelColor(195,53)==white &&
        image.pixelColor(42,105)==QColor(34,139,34) && image.pixelColor(117,114)==QColor(135,206,235) &&
        image.pixelColor(194,100)==QColor(255,165,0) && image.pixelColor(195,126)==QColor(255,165,0) &&
        image.pixelColor(180,116)==white;
    if(!match)std::cerr<<"GraphWPF polygon geometry or colors differ\n";
    return match;
}

bool window_image(const QTemporaryDir& directory,const QByteArray& output){
    const auto expected=QStringLiteral("800|600|Графика WPF\n120|80\n220|150|Холст\n220|150|110|75\nРисунок\n").toUtf8();
    if(output!=expected){
        std::cerr<<"GraphWPF window dimensions, centers or captions differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph-wpf-window.png"));
    if(image.size()!=QSize(220,150)){
        std::cerr<<"Resized GraphWPF window has incorrect dimensions\n";
        return false;
    }
    const QColor alice(240,248,255),green(34,139,34);
    const bool match=image.pixelColor(15,15)==alice && image.pixelColor(180,135)==alice &&
        image.pixelColor(10,10)==QColor(Qt::red) && image.pixelColor(11,10)==alice &&
        image.pixelColor(108,70)==green && image.pixelColor(115,77)==green &&
        image.pixelColor(32,22)==QColor(255,127,80) && image.pixelColor(170,98)==QColor(255,215,0);
    if(!match)std::cerr<<"GraphWPF window clear color or center differs\n";
    return match;
}

bool loaded_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="130|60|1|130|60\n130\n420|240\n"){
        std::cerr<<"GraphWPF bitmap dimensions or filename evaluation differ\n"<<output.constData();
        return false;
    }
    const QImage source(directory.filePath(QStringLiteral("узор.png")));
    const QImage canvas(directory.filePath("graph-wpf-image-load.png"));
    if(source.size()!=QSize(130,60) || canvas.size()!=QSize(420,240)){
        std::cerr<<"GraphWPF source or composed image has incorrect dimensions\n";
        return false;
    }
    const QColor gold(255,215,0),green(34,139,34),alice(240,248,255);
    const bool match=canvas.pixelColor(14,88)==gold && canvas.pixelColor(28,100)==green &&
        canvas.pixelColor(165,25)==gold && canvas.pixelColor(184,33)==green &&
        canvas.pixelColor(242,138)==gold && canvas.pixelColor(258,150)==green &&
        canvas.pixelColor(13,13)==green && canvas.pixelColor(145,8)==alice &&
        canvas.pixelColor(380,140)==alice;
    if(!match)std::cerr<<"GraphWPF bitmap placement or scale differs\n";
    return match;
}

bool graph3d_image(const QTemporaryDir& directory,const QString& profile,const QByteArray& output){
    const bool overlapping=profile=="boxes3d";
    const bool spheres=profile=="spheres3d";
    if(overlapping && output!="4|5|1|255\n"){
        std::cerr<<"Graph3D camera or background properties differ\n"<<output.constData();
        return false;
    }
    QString filename="graph3d-cube.png";
    if(overlapping)filename="graph3d-boxes.png";
    if(spheres)filename="graph3d-spheres.png";
    const QImage image(directory.filePath(filename));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D output has incorrect dimensions\n";
        return false;
    }
    QRect bounds;
    const QColor white(Qt::white);
    for(int y=0;y<image.height();++y){
        for(int x=0;x<image.width();++x){
            if(image.pixelColor(x,y)!=white)bounds|=QRect(x,y,1,1);
        }
    }
    QRect expected(162,90,310,329);
    if(overlapping)expected=QRect(189,113,276,270);
    if(spheres)expected=QRect(189,109,316,312);
    if(bounds!=expected){
        std::cerr<<"Graph3D silhouette differs\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    bool match=sample(285,270,31,46,72) && sample(373,261,53,79,125) && sample(316,160,73,108,172);
    if(overlapping)
        match=sample(250,150,129,26,26) && sample(270,290,11,43,11) && sample(400,260,19,73,18);
    if(spheres)
        match=sample(230,225,85,72,1) && sample(390,245,27,109,27) && sample(310,350,10,37,10);
    if(!match)std::cerr<<"Graph3D lighting or depth ordering differs\n";
    return match;
}

bool graph3d_object_images(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-0.5|0|1|True\n0|0|0|False\n"){
        std::cerr<<"Graph3D object aliases or properties differ\n"<<output.constData();
        return false;
    }
    const QImage hidden(directory.filePath("graph3d-object-hidden.png"));
    const QImage shown(directory.filePath("graph3d-object-shown.png"));
    if(hidden.size()!=QSize(640,480) || shown.size()!=hidden.size()){
        std::cerr<<"Graph3D object output has incorrect dimensions\n";
        return false;
    }
    const auto near=[](QColor color,int red,int green,int blue){
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=hidden.pixelColor(310,399)==QColor(Qt::white) &&
        near(shown.pixelColor(310,399),78,1,1) && near(shown.pixelColor(320,320),77,1,1) &&
        near(hidden.pixelColor(320,240),119,101,1) && hidden.pixelColor(320,240)==shown.pixelColor(320,240);
    if(!match)std::cerr<<"Graph3D moved or hidden geometry differs\n";
    return match;
}

bool graph3d_cones_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="2.1|0.65|False|0|0.36\n"){
        std::cerr<<"Graph3D conical properties differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-cones.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D cone image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(216,155,41,51,54) && sample(217,212,67,57,1) && sample(307,286,11,43,11) &&
        sample(434,211,73,108,172) && sample(425,306,31,46,72) && image.pixelColor(10,10)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D cone surface, cap or interior material differs\n";
    return match;
}

bool graph3d_rotations_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-754|-208|866|453|211\n"){
        std::cerr<<"Graph3D pivot, rotation order or local axes differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-rotations.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D rotation image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(221,240,54,81,128) && sample(238,255,26,39,61) &&
        sample(300,219,101,86,1) && sample(284,222,126,107,1) &&
        sample(414,244,25,101,25) && sample(421,268,23,93,24) && image.pixelColor(10,10)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D rotated surfaces or lighting differ\n";
    return match;
}

bool graph3d_scale_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-1720|-87|1400|-900\n"){
        std::cerr<<"Graph3D scale around a pivot or signed local axes differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-scale.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D scale image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(220,250,10,39,10) && sample(220,280,9,32,9) &&
        sample(400,246,77,65,1) && sample(425,247,68,58,1) && sample(404,315,77,65,1) &&
        image.pixelColor(246,342)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D scaled surfaces, reflection or collapsed geometry differ\n";
    return match;
}

bool graph3d_local_move_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-1400|1100|200\n1390|550|650\n"){
        std::cerr<<"Graph3D coordinate properties or local movement differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-local-move.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D local movement image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(220,220,31,46,72) && sample(390,208,16,62,16) &&
        sample(390,235,11,41,11) && sample(410,241,12,43,12) && image.pixelColor(320,320)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D translated surfaces differ\n";
    return match;
}

bool graph3d_camera_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="10000\n3714|-7228|5671|1\n-4945|7453|-5700|1\n"){
        std::cerr<<"Graph3D camera distance, movement or rotation differs\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-camera.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D camera image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(290,250,31,46,72) && sample(275,283,31,46,72) &&
        sample(490,260,21,84,21) && sample(505,240,30,119,30) &&
        image.pixelColor(320,320)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D view after camera movement differs\n";
    return match;
}

bool graph3d_triangle_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-120|140|10|110\n"){
        std::cerr<<"Graph3D triangle vertices or object position differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("graph3d-triangle.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"Graph3D triangle image has incorrect dimensions\n";
        return false;
    }
    const auto sample=[&](int x,int y,int red,int green,int blue){
        const auto color=image.pixelColor(x,y);
        return std::abs(color.red()-red)<=2 && std::abs(color.green()-green)<=2 &&
            std::abs(color.blue()-blue)<=2;
    };
    const bool match=sample(220,245,77,65,1) && sample(410,241,29,44,69) &&
        sample(368,260,14,55,14) && image.pixelColor(320,320)==QColor(Qt::white);
    if(!match)std::cerr<<"Graph3D triangle faces or shared depth differ\n";
    return match;
}

struct TextLabel { QColor color; QRect expected; Qt::Alignment horizontal; };

bool graph_wpf_text_bounds(const QImage& image,std::span<const TextLabel> labels){
    if(image.size()!=QSize(320,200)){
        std::cerr<<"GraphWPF text image has incorrect dimensions\n";
        return false;
    }
    for(const auto& [ink,expected,horizontal]:labels){
        QRect bounds;
        std::size_t pixels=0;
        for(int y=0;y<image.height();++y){
            for(int x=0;x<image.width();++x){
                const auto color=image.pixelColor(x,y);
                if(std::abs(color.red()-ink.red())>32 || std::abs(color.green()-ink.green())>32 ||
                    std::abs(color.blue()-ink.blue())>32)continue;
                bounds|=QRect(x,y,1,1);
                ++pixels;
            }
        }
        const auto anchor=[&](QRect box){
            if(horizontal==Qt::AlignLeft)return box.left();
            if(horizontal==Qt::AlignRight)return box.right();
            return box.center().x();
        };
        // Qt can select different substitute fonts when Arial is unavailable.
        const auto width_tolerance=std::max(7,expected.width()/4);
        if(pixels<30 || std::abs(anchor(bounds)-anchor(expected))>7 ||
            std::abs(bounds.width()-expected.width())>width_tolerance ||
            std::abs(bounds.top()-expected.top())>7 || std::abs(bounds.bottom()-expected.bottom())>7){
            std::cerr<<"GraphWPF text bounds differ for "<<ink.name().toStdString()<<'\n';
            return false;
        }
    }
    return true;
}

bool graph_wpf_text_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="Arial|14|0\nArial|20|139|1\n"){
        std::cerr<<"GraphWPF font defaults or text evaluation differ\n"<<output.constData();
        return false;
    }
    const std::array labels{
        TextLabel{QColor(34,139,34),QRect(25,23,128,22),Qt::AlignLeft},
        TextLabel{QColor(100,149,237),QRect(36,74,103,19),Qt::AlignLeft},
        TextLabel{QColor(220,20,60),QRect(45,118,22,15),Qt::AlignLeft},
        TextLabel{QColor(255,140,0),QRect(207,92,43,26),Qt::AlignHCenter},
        TextLabel{QColor(128,0,128),QRect(228,157,57,19),Qt::AlignRight},
    };
    return graph_wpf_text_bounds(QImage(directory.filePath("graph-wpf-text.png")),labels);
}

bool graph_wpf_drawtext_image(const QTemporaryDir& directory,const QByteArray& output){
    const auto lines=output.trimmed().split('\n');
    if(lines.size()!=3 || lines[2]!="True")return false;
    const auto first=lines[0].split('|'), second=lines[1].split('|');
    if(first.size()!=2 || second.size()!=3 || second[2]!="0")return false;
    // The test compares line layout while allowing the system to substitute fonts.
    const auto line_height=first[1].toInt();
    if(std::abs(first[0].toInt()-10478)>2600 || std::abs(line_height-2300)>400 ||
        std::abs(second[0].toInt()-2225)>600 || std::abs(second[1].toInt()-2*line_height)>1){
        std::cerr<<"GraphWPF text measurement differs\n"<<output.constData();
        return false;
    }
    const std::array labels{
        TextLabel{QColor(34,139,34),QRect(24,32,59,15),Qt::AlignLeft},
        TextLabel{QColor(100,149,237),QRect(226,45,71,19),Qt::AlignRight},
        TextLabel{QColor(255,140,0),QRect(66,96,57,29),Qt::AlignHCenter},
        TextLabel{QColor(220,20,60),QRect(225,152,22,15),Qt::AlignHCenter},
    };
    return graph_wpf_text_bounds(QImage(directory.filePath("graph-wpf-drawtext.png")),labels);
}

bool graph_wpf_rect_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="151|65|136|54\n151|65|287|119|1|1\n"){
        std::cerr<<"GraphWPF GRect edges or DrawText arguments differ\n"<<output.constData();
        return false;
    }
    const std::array labels{
        TextLabel{QColor(34,139,34),QRect(46,37,85,18),Qt::AlignHCenter},
        TextLabel{QColor(220,20,60),QRect(265,99,21,15),Qt::AlignRight},
    };
    return graph_wpf_text_bounds(QImage(directory.filePath("graph-wpf-rect.png")),labels);
}

bool graph_wpf_coordinates_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="-4|4|-2.5|2.5|5\n-10|150|-92.5|7.5|2\n-4|4|-3|2|5\n"){
        std::cerr<<"GraphWPF coordinate range or pen width differs\n"<<output.constData();
        return false;
    }
    const QImage math(directory.filePath("graph-wpf-coordinates-math.png"));
    const QImage standard(directory.filePath("graph-wpf-coordinates-standard.png"));
    const QImage grid(directory.filePath("graph-wpf-coordinates-grid.png"));
    const auto size=QSize(320,200);
    if(math.size()!=size || standard.size()!=size || grid.size()!=size)return false;
    const QColor blue(100,149,237),green(34,139,34);
    const auto near=[](QColor a,QColor b){
        return std::abs(a.red()-b.red())<=6 && std::abs(a.green()-b.green())<=6 &&
            std::abs(a.blue()-b.blue())<=6;
    };
    if(!near(math.pixelColor(60,80),blue) || !near(math.pixelColor(200,140),green) ||
        !near(math.pixelColor(200,60),Qt::white) || !near(standard.pixelColor(160,160),blue) ||
        !near(standard.pixelColor(60,80),Qt::white) || !near(grid.pixelColor(160,60),Qt::black) ||
        !near(grid.pixelColor(61,119),Qt::black) || !near(grid.pixelColor(80,13),QColor(211,211,211)) ||
        !near(grid.pixelColor(100,54),Qt::white)){
        std::cerr<<"GraphWPF coordinate PNG shape or grid position differs\n";
        return false;
    }
    int arc_pixels=0;
    for(int y=59;y<85;++y)
        for(int x=259;x<285;++x)
            if(near(math.pixelColor(x,y),QColor(255,140,0)))++arc_pixels;
    if(arc_pixels<25)return false;
    const std::array labels{TextLabel{QColor(128,0,128),QRect(102,139,29,10),Qt::AlignLeft}};
    return graph_wpf_text_bounds(math,labels);
}

bool graph_wpf_arrows_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="8|3.2\n2|16|7\n"){
        std::cerr<<"GraphWPF arrow sizes or point evaluation differ\n"<<output.constData();
        return false;
    }
    const QImage standard(directory.filePath("graph-wpf-arrows.png"));
    const QImage math(directory.filePath("graph-wpf-arrows-math.png"));
    if(standard.size()!=QSize(320,200) || math.size()!=standard.size())return false;
    if(standard.pixelColor(75,40)!=QColor(34,139,34) ||
        standard.pixelColor(124,40).value()>8 || standard.pixelColor(90,100)!=QColor(220,20,60) ||
        standard.pixelColor(139,100)!=Qt::black || standard.pixelColor(136,97)!=Qt::black ||
        standard.pixelColor(55,159)!=Qt::white || math.pixelColor(100,140)!=QColor(100,149,237) ||
        math.pixelColor(229,140)!=Qt::black || math.pixelColor(229,133)!=Qt::white ||
        math.pixelColor(200,60)!=Qt::white){
        std::cerr<<"GraphWPF arrow shaft or tip color and position differ\n";
        return false;
    }
    return true;
}

bool graph_wpf_lines_image(const QTemporaryDir& directory){
    const QImage image(directory.filePath("graph-wpf-lines.png"));
    if(image.size()!=QSize(320,200))return false;
    const QColor green(34,139,34),crimson(220,20,60);
    if(image.pixelColor(80,30)!=green || image.pixelColor(80,75)!=green ||
        image.pixelColor(80,52)!=Qt::white || image.pixelColor(240,110)!=crimson ||
        image.pixelColor(240,160)!=crimson || image.pixelColor(240,135)!=Qt::white){
        std::cerr<<"GraphWPF Lines segment positions or colors differ\n";
        return false;
    }
    return true;
}

bool graph_wpf_pixels_image(const QTemporaryDir& directory,const QByteArray& output){
    const QImage image(directory.filePath("graph-wpf-pixels.png"));
    if(output!="XYP|4|3\n" || image.size()!=QSize(160,100)){
        std::cerr<<"GraphWPF DrawPixels dimensions or argument order differ\n";
        return false;
    }
    const QColor crimson(220,20,60),green(34,139,34),orange(255,140,0),blue(100,149,237),
        blended(127,127,255),purple(128,0,128);
    if(image.pixelColor(10,12)!=crimson || image.pixelColor(13,12)!=green ||
        image.pixelColor(11,13)!=orange || image.pixelColor(12,13)!=blue ||
        image.pixelColor(11,14)!=blended || image.pixelColor(12,14)!=purple ||
        image.pixelColor(13,14)!=Qt::white || image.pixelColor(30,40)!=orange ||
        image.pixelColor(31,40)!=blue || image.pixelColor(30,41)!=blended ||
        image.pixelColor(31,41)!=purple || image.pixelColor(32,41)!=Qt::white){
        std::cerr<<"GraphWPF DrawPixels raster orientation, crop or alpha differs\n";
        return false;
    }
    return true;
}

bool graph_wpf_set_pixels_image(const QTemporaryDir& directory,const QByteArray& output){
    const QImage image(directory.filePath("graph-wpf-set-pixels.png"));
    if(output!="00|01|10|11|\n" || image.size()!=QSize(160,100)){
        std::cerr<<"GraphWPF SetPixels callback order or dimensions differ\n";
        return false;
    }
    const QColor crimson(220,20,60),green(34,139,34),orange(255,140,0),blended(127,127,255);
    if(image.pixelColor(50,60)!=crimson || image.pixelColor(51,60)!=green ||
        image.pixelColor(50,61)!=orange || image.pixelColor(51,61)!=blended ||
        image.pixelColor(60,70)!=Qt::white || image.pixelColor(63,73)!=Qt::white ||
        image.pixelColor(80,85)!=QColor(128,0,128)){
        std::cerr<<"GraphWPF SetPixels color or empty region differs\n";
        return false;
    }
    return true;
}

bool graph_wpf_pixel_budget(const QTemporaryDir& directory){
    const QImage image(directory.filePath("graphwpf-large-pixels.png"));
    if(image.size()!=QSize(420,215))return false;
    return image.pixelColor(35,46)==QColor(0,0,190) &&
        image.pixelColor(184,157)==QColor(255,255,190) &&
        image.pixelColor(235,46)==QColor(240,248,255) &&
        image.pixelColor(384,157)==QColor(100,255,230);
}

bool plot_wpf_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!=QStringLiteral("Линейный график|4|4\n").toUtf8()){
        std::cerr<<"PlotWPF title or range differs\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("plot-reference.png"));
    if(image.size()!=QSize(480,320)){
        std::cerr<<"PlotWPF output has incorrect dimensions\n";
        return false;
    }
    // Samples lie along the two series in the reference Chart control.
    const auto line_near=[&](int cx,int cy,bool red){
        for(int y=cy-6;y<=cy+6;++y){
            for(int x=cx-6;x<=cx+6;++x){
                const auto color=image.pixelColor(x,y);
                if(color.green()<100 && (red ? color.red()>170 && color.blue()<100
                    : color.blue()>170 && color.red()<100))return true;
            }
        }
        return false;
    };
    const bool match=line_near(76,191,true) && line_near(310,115,true) &&
        line_near(76,124,false) && line_near(421,225,false);
    if(!match)std::cerr<<"PlotWPF line positions differ\n";
    return match;
}

bool plot_color_near(const QImage& image,int cx,int cy,QColor expected){
    for(int y=cy-6;y<=cy+6;++y)
        for(int x=cx-6;x<=cx+6;++x)
            if(image.pixelColor(x,y)==expected)return true;
    return false;
}

bool plot_wpf_markers(const QTemporaryDir& directory,const QByteArray& output){
    if(output!=QStringLiteral("Маркеры|3\n").toUtf8()){
        std::cerr<<"PlotWPF marker enum or chart alias differs\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("plot-markers.png"));
    if(image.size()!=QSize(480,320)){
        std::cerr<<"PlotWPF marker image has incorrect dimensions\n";
        return false;
    }
    const bool match=plot_color_near(image,137,221,Qt::red) && plot_color_near(image,137,94,Qt::blue) &&
        plot_color_near(image,137,158,QColor(0,128,0)) && plot_color_near(image,248,94,QColor(128,0,128)) &&
        plot_color_near(image,360,221,QColor(255,165,0));
    if(!match)std::cerr<<"PlotWPF marker colors or positions differ\n";
    return match;
}

bool plot_wpf_series_images(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="255|255\n139|128\n"){
        std::cerr<<"PlotWPF indexed series colors differ\n"<<output.constData();
        return false;
    }
    const QImage before(directory.filePath("plot-series-before.png"));
    const QImage after(directory.filePath("plot-series-after.png"));
    if(before.size()!=QSize(480,320) || after.size()!=before.size()){
        std::cerr<<"PlotWPF series image has incorrect dimensions\n";
        return false;
    }
    const QColor green(34,139,34),purple(128,0,128);
    const bool match=plot_color_near(before,80,253,Qt::red) && plot_color_near(before,137,221,Qt::blue) &&
        plot_color_near(after,80,65,green) && plot_color_near(after,400,245,green) &&
        plot_color_near(after,137,158,purple) && plot_color_near(after,360,158,purple) &&
        !plot_color_near(after,137,221,Qt::blue);
    if(!match)std::cerr<<"PlotWPF updated line or markers differ\n";
    return match;
}

bool plot_wpf_grid_image(const QTemporaryDir& directory,const QByteArray& output){
    if(output!="2|2|8\n"){
        std::cerr<<"PlotWPF grid properties differ\n"<<output.constData();
        return false;
    }
    const QImage image(directory.filePath("plot-grid.png"));
    if(image.size()!=QSize(640,480)){
        std::cerr<<"PlotWPF grid image has incorrect dimensions\n";
        return false;
    }
    const QColor colors[]{Qt::red,Qt::blue,QColor(0,128,0),QColor(128,0,128)};
    int colored_pixels[4]{};
    for(int y=0;y<image.height();++y){
        for(int x=0;x<image.width();++x){
            const auto quadrant=(y/240)*2+x/320;
            const auto color=image.pixelColor(x,y);
            for(int index=0;index<4;++index){
                if(color!=colors[index])continue;
                if(index!=quadrant){
                    std::cerr<<"PlotWPF drew a series outside its grid cell\n";
                    return false;
                }
                ++colored_pixels[index];
            }
        }
    }
    const bool match=colored_pixels[0]>35 && colored_pixels[1]>35 &&
        colored_pixels[2]>35 && colored_pixels[3]>35 && image.pixelColor(320,240)==QColor(Qt::white);
    if(!match)std::cerr<<"PlotWPF grid has incorrect plot positions or margins\n";
    return match;
}

int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    const auto args=app.arguments();
    const bool pen=args.size()==4 && args[3]=="pen";
    const bool turtle=args.size()==4 && args[3]=="turtle";
    const bool arc=args.size()==4 && args[3]=="arc";
    const bool point=args.size()==4 && args[3]=="point";
    const bool polygon=args.size()==4 && args[3]=="polygon";
    const bool window=args.size()==4 && args[3]=="window";
    const bool bitmap=args.size()==4 && args[3]=="bitmap";
    const bool graph3d=args.size()==4 && (args[3]=="cube3d" || args[3]=="boxes3d" || args[3]=="spheres3d");
    const bool object3d=args.size()==4 && args[3]=="object3d";
    const bool cones3d=args.size()==4 && args[3]=="cones3d";
    const bool rotations3d=args.size()==4 && args[3]=="rotations3d";
    const bool scale3d=args.size()==4 && args[3]=="scale3d";
    const bool local_move3d=args.size()==4 && args[3]=="local-move3d";
    const bool camera3d=args.size()==4 && args[3]=="camera3d";
    const bool triangle3d=args.size()==4 && args[3]=="triangle3d";
    const bool text=args.size()==4 && args[3]=="text";
    const bool drawtext=args.size()==4 && args[3]=="drawtext";
    const bool rect=args.size()==4 && args[3]=="rect";
    const bool coordinates=args.size()==4 && args[3]=="coordinates";
    const bool arrows=args.size()==4 && args[3]=="arrows";
    const bool lines=args.size()==4 && args[3]=="lines";
    const bool pixels=args.size()==4 && args[3]=="pixels";
    const bool pixel_cells=args.size()==4 && args[3]=="pixel-cells";
    const bool pixel_budget=args.size()==4 && args[3]=="pixel-budget";
    const bool plot=args.size()==4 && args[3]=="plot";
    const bool markers=args.size()==4 && args[3]=="markers";
    const bool plot_series=args.size()==4 && args[3]=="plot-series";
    const bool plot_grid=args.size()==4 && args[3]=="plot-grid";
    if(args.size()!=3 && !pen && !turtle && !arc && !point && !polygon && !window && !bitmap && !graph3d && !object3d && !cones3d &&
        !rotations3d && !scale3d && !local_move3d && !camera3d && !triangle3d && !text && !drawtext && !rect && !coordinates && !arrows && !lines && !pixels && !pixel_cells && !pixel_budget &&
        !plot && !markers && !plot_series && !plot_grid)
        return 1;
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
    if(arc)return arc_image(directory) ? 0 : 1;
    if(point)return point_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(polygon)return polygon_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(window)return window_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(bitmap)return loaded_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(object3d)
        return graph3d_object_images(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(cones3d)
        return graph3d_cones_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(rotations3d)
        return graph3d_rotations_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(scale3d)
        return graph3d_scale_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(local_move3d)
        return graph3d_local_move_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(camera3d)
        return graph3d_camera_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(triangle3d)
        return graph3d_triangle_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(text)
        return graph_wpf_text_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(drawtext)
        return graph_wpf_drawtext_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(rect)
        return graph_wpf_rect_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(coordinates)
        return graph_wpf_coordinates_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(arrows)
        return graph_wpf_arrows_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(lines)return graph_wpf_lines_image(directory) ? 0 : 1;
    if(pixels)
        return graph_wpf_pixels_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(pixel_cells)
        return graph_wpf_set_pixels_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(pixel_budget)return graph_wpf_pixel_budget(directory) ? 0 : 1;
    if(plot)
        return plot_wpf_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(markers)
        return plot_wpf_markers(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(plot_series)
        return plot_wpf_series_images(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(plot_grid)
        return plot_wpf_grid_image(directory,runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
    if(graph3d)
        return graph3d_image(directory,args[3],runner.readAllStandardOutput().replace("\r","")) ? 0 : 1;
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

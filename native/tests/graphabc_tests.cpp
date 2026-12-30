#include "abc/core.hpp"
#include "abc/graph_command.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>

namespace {
int failures=0;
void check(bool value,const char* message){if(!value){++failures;std::cerr<<message<<'\n';}}
template<class F> void error(F action,std::string_view code){
    try{action();check(false,"Expected GraphABC diagnostic");}
    catch(const abc::Error& failure){check(failure.code==code && !failure.russian.empty(),"Wrong GraphABC diagnostic");}
}
}
int main(){
    unsigned initialized=0,pixels=0,queries=0,cleared=0,saved=0;
    abc::ExecutionOptions options;
    options.graph_screen_size=[](auto){return abc::GraphImageSize{800,600};};
    options.graph=[&](const abc::GraphCommand& command,auto){
        check(command.surface==abc::GraphSurface::abc,"GraphABC command escaped its surface");
        using K=abc::GraphCommand::Kind;
        if(command.kind==K::canvas_init){++initialized;check(command.x==800 && command.y==600 && command.a==640 && command.b==480,"Screen backing/view dimensions differ");}
        else if(command.kind==K::pixel_cells){++pixels;check(command.x==1 && command.y==2 && command.pixels.size()==1 && command.pixels[0]==0xffff0000U,"Pixel payload was not consumed correctly");}
        else if(command.kind==K::rectangle){++cleared;check(!command.stroke && command.fill && command.fill_argb==0xffffffffU && command.a==640 && command.b==480,"ClearWindow must fill only its view");}
        else if(command.kind==K::save){++saved;check(command.text==u"image.png","Save path differs");}
    };
    options.graph_pixel=[&](const abc::GraphCommand& command,auto){++queries;
        check(command.kind==abc::GraphCommand::Kind::read_pixel && command.surface==abc::GraphSurface::abc && command.x==1 && command.y==2,"Wrong pixel query");
        return std::uint32_t{0xff112233};};
    const auto program=abc::compile("uses GraphABC;begin SetPixel(1,2,clRed);PutPixel(-1,0,clBlue);"
        "var pixel:=GetPixel(1,2);Writeln(pixel,'|',pixel.IsNamedColor);ClearWindow;SaveWindow('image.png');"
        "Writeln(WindowWidth,'|',WindowHeight,'|',WindowCaption);end.");
    const auto local=std::find_if(program.locals.begin(),program.locals.end(),[](const auto& value){return value.name=="pixel";});
    check(local!=program.locals.end() && abc::compound(local->type)
        && program.types[static_cast<unsigned>(local->type)-64].display_name=="System.Drawing.Color","GetPixel result type is not known at compile time");
    for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
        check(abc::execute(program,input,output,options)==0 && output.str()=="Color [A=255, R=17, G=34, B=51]|False\n640|480|GraphABC.NET\n","GraphABC result/state differs");}
    check(initialized==2 && pixels==2 && queries==2 && cleared==2 && saved==2,"Graphics initialization, clipping or query count differs");
    for(const auto body:{"SetPixel(1.0,2,clRed)","GetPixel(1.0,2)","ClearWindow(17)","SaveWindow(1)","WindowWidth(1)","SetPixel(1,2)","GetPixel(1,2,3)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin var p:=SetPixel;p(1.5,2.5,GraphWPF.Colors.Red);end.");
    (void)abc::compile("uses GraphWPF,GraphABC;begin var p:=SetPixel;p(1,2,GraphABC.clRed);end.");
    error([&]{(void)abc::compile("uses GraphABC,GraphWPF;begin var p:=SetPixel;p(1,2,GraphABC.clRed);end.");},"E_TYPE");
    error([&]{(void)abc::compile("uses GraphWPF,GraphABC;begin var p:=SetPixel;p(1,2,GraphWPF.Colors.Red);end.");},"E_TYPE");
    for(const auto body:{"SetPixel(1,2,clRed)","GetPixel(1,2)","ScreenWidth"})
        error([&]{std::istringstream input;std::ostringstream output;abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output);},"E_GRAPHICS");
    for(const auto body:{"GetPixel(-1,0)","GetPixel(800,0)","GetPixel(0,600)"})
        error([&]{std::istringstream input;std::ostringstream output;abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output,options);},"E_BOUNDS");
    auto invalid=options;invalid.graph_screen_size=[](auto){return abc::GraphImageSize{0,600};};
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(program,input,output,invalid);},"E_LIMIT");
    for(const auto body:{"SaveWindow('')","SaveWindow(nil)","SaveWindow('a'+#0+'b')","LoadWindow('')","FillWindow(nil)","LoadWindow('a'+#0+'b')"})
        error([&]{std::istringstream input;std::ostringstream output;abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output,options);},"E_ARGUMENT");
    for(const auto body:{"SetWindowSize(80)","SetWindowHeight(2.5)","SetWindowWidth('test')","WindowCenter(1)","LoadWindow(12)","FillWindow(1,2)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto body:{"SetWindowWidth(0)","SetWindowHeight(-1)","SetWindowSize(16385,1)","SetWindowSize(8192,8193)"})
        error([&]{std::istringstream input;std::ostringstream output;
            abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output,options);},"E_LIMIT");
    error([&]{std::istringstream input;std::ostringstream output;
        abc::execute(abc::compile("uses GraphABC;begin LoadWindow('missing.png');end."),input,output,options);},"E_GRAPHICS");
    {
        using Kind=abc::GraphCommand::Kind;
        auto view=options;
        unsigned starts=0,images=0;
        std::vector<std::pair<int,int>> sizes;
        view.graph=[&](const abc::GraphCommand& command,auto){
            check(command.surface==abc::GraphSurface::abc,"Wrong resize surface");
            if(command.kind==Kind::canvas_init)++starts;
            if(command.kind==Kind::resize)sizes.emplace_back(int(command.x),int(command.y));
        };
        view.graph_window_image=[&](const abc::GraphCommand& command,auto){
            check(command.kind==Kind::image && command.surface==abc::GraphSurface::abc && command.text==u"фото.png"
                && command.fill==(images%2==0),"Wrong GraphABC image operation or name");
            ++images;
            return abc::GraphImageSize{305,211};
        };
        const auto viewport=abc::compile(R"(uses GraphABC;
          begin
            var center: function: Point := WindowCenter;
            var old := center();
            var resize: procedure(w,h: integer) := GraphABC.SetWindowSize;
            resize(321,201);
            SetWindowWidth(541);
            SetWindowHeight(377);
            var tile:procedure(s:string):=FillWindow;
            tile('фото.png');
            Writeln(GraphBoxWidth,'|',GraphBoxHeight,'|',old.X,'|',old.Y);
            LoadWindow('фото.png');
            var current:=WindowCenter;
            Writeln(WindowWidth,'|',WindowHeight,'|',current.X,'|',current.Y);
          end.)");
        for(unsigned n=0;n<2;++n){
            std::istringstream input;std::ostringstream output;sizes.clear();
            check(abc::execute(viewport,input,output,view)==0 && output.str()=="541|377|320|240\n305|211|152|105\n",
                "Window view, center snapshot or reset differs");
            check(sizes==std::vector<std::pair<int,int>>{{321,201},{541,201},{541,377}},
                "Single-axis resize must preserve the other dimension");
        }
        check(starts==2 && images==4,"Window image or backing allocation count differs");
    }
    {std::istringstream input;std::ostringstream output;
        check(abc::execute(abc::compile("uses GraphABC;begin Write('before');CloseWindow;Write('after');end."),input,output)==-1 && output.str()=="before","CloseWindow must stop only this execution with source exit code");}
    {std::istringstream input;std::ostringstream output;const auto shadowed=abc::compile("uses GraphABC;procedure SetPixel(x,y:integer;c:Color);begin Writeln('user');end;begin SetPixel(1,2,clRed);end.");
        check(abc::execute(shadowed,input,output)==0 && output.str()=="user\n","User graphics names must retain priority");}
    {std::vector<std::u16string> captions;auto title_options=options;
        title_options.graph=[&](const abc::GraphCommand& command,auto){if(command.kind==abc::GraphCommand::Kind::caption)captions.emplace_back(command.text);};
        const auto title_program=abc::compile("uses GraphABC;var calls:=0;function Next:string;begin calls+=1;Result:='x'+#0+'y';end;"
            "begin Writeln(WindowTitle);var setter:procedure(s:string):=SetWindowTitle;setter(Next());"
            "Writeln(WindowTitle,'|',WindowCaption,'|',calls);SetWindowCaption(nil);Writeln('[',WindowTitle,']');end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(title_program,input,output,title_options)==0 && output.str()=="GraphABC.NET\nx|x|1\n[]\n","Window title state, argument count or execution reset differs");}
        check(captions==std::vector<std::u16string>{u"GraphABC.NET",u"x",u"",u"GraphABC.NET",u"x",u""},"Caption commands must share normalized title state");
    }
    for(const auto body:{"SetWindowTitle(1)","SetWindowCaption(1.0)","WindowTitle(1)","SetWindowTitle('a','b')"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    {std::istringstream input;std::ostringstream output;
        check(abc::execute(abc::compile("uses GraphABC;function WindowTitle:string:='user';begin Writeln(WindowTitle,'|',GraphABC.WindowTitle);end."),input,output)==0
            && output.str()=="user|GraphABC.NET\n","Local title reader must retain priority");}
    {const auto state=abc::compile("uses GraphABC;begin Writeln(PenColor.ToString,'|',PenWidth,'|',PenX,'|',PenY,'|',SmoothingIsOn);"
        "SetPenColor(clFuchsia);Writeln(PenColor=clFuchsia,'|',PenColor=clMagenta);SetPenColor(Color.Empty);Writeln(PenColor.IsEmpty,'|',PenColor=ARGB(0,0,0,0));"
        "SetPenWidth(16777217);MoveTo(integer.MaxValue,integer.MinValue);MoveRel(1,-1);SetSmoothingOff;Writeln(PenWidth,'|',PenX,'|',PenY,'|',SmoothingIsOn);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(state,input,output)==0 && output.str()=="Color [Black]|1|0|0|True\nTrue|False\nFalse|True\n16777216|-2147483648|2147483647|False\n",
                "Pen color state, Single width, wrapped position or per-execution reset differs");}}
    for(const auto body:{"SetPenColor(1)","SetPenWidth(1.5)","MoveTo(1.5,2)","SetSmoothing(1)","PenX(1)","var f:()->real:=PenWidth"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{std::istringstream input;std::ostringstream output;abc::execute(abc::compile("uses GraphABC;begin SetPenWidth(integer.MaxValue);Writeln(PenWidth);end."),input,output);},"E_OVERFLOW");
    (void)abc::compile("uses GraphWPF,GraphABC;begin var move:=MoveTo;move(1,2);end.");
    {std::vector<abc::GraphCommand> lines;auto line_options=options;
        line_options.graph=[&](const abc::GraphCommand& command,auto){if(command.kind==abc::GraphCommand::Kind::line)lines.push_back(command);};
        const auto drawing=abc::compile("uses GraphABC;begin MoveTo(1,2);SetPenColor(clRed);SetPenWidth(3);SetSmoothingOff;"
            "LineTo(4,5);LineRel(2,-1,clBlue);var colored:procedure(x,y:integer;c:Color):=LineTo;colored(8,9,clGreen);"
            "Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,line_options)==0 && output.str()=="8|9|Color [Red]|3\n",
                "GraphABC line motion, color override or execution reset differs");}
        check(lines.size()==6,"GraphABC line count differs");
        if(lines.size()==6)for(unsigned n=0;n<2;++n){const auto& first=lines[n*3];const auto& second=lines[n*3+1];const auto& third=lines[n*3+2];
            check(first.surface==abc::GraphSurface::abc && first.x==1 && first.y==2 && first.a==4 && first.b==5
                && first.stroke_argb==0xffff0000U && first.width==3 && !first.antialias,"LineTo did not use current pen");
            check(second.x==4 && second.y==5 && second.a==6 && second.b==4 && second.stroke_argb==0xff0000ffU
                && second.width==1 && !second.antialias,"Colored LineRel did not use independent one-pixel pen");
            check(third.x==6 && third.y==4 && third.a==8 && third.b==9 && third.stroke_argb==0xff008000U
                && third.width==1,"Saved colored LineTo did not draw from updated position");
        }
    }
    for(const auto body:{"LineTo(1.5,2)","LineRel(1)","LineTo(1,2,3)","LineRel(1,2,clRed,clBlue)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    {std::vector<abc::GraphCommand> lines;auto line_options=options;
        line_options.graph=[&](const abc::GraphCommand& command,auto){if(command.kind==abc::GraphCommand::Kind::line)lines.push_back(command);};
        const auto drawing=abc::compile("uses GraphABC;begin MoveTo(100,200);SetPenColor(clRed);SetPenWidth(3);SetSmoothingOff;"
            "Line(1,2,4,5);Line(2,3,7,9,clBlue);Line(Pnt(10,11),Pnt(15,16));Line(Pnt(20,21),Pnt(25,26),clGreen);"
            "Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,line_options)==0 && output.str()=="100|200|Color [Red]|3\n",
                "GraphABC Line changed the current pen state or failed on reuse");}
        check(lines.size()==8,"GraphABC Line overload count differs");
        if(lines.size()==8)for(unsigned n=0;n<2;++n){
            const auto& base=lines[n*4];const auto& colored=lines[n*4+1];
            const auto& point=lines[n*4+2];const auto& point_colored=lines[n*4+3];
            check(base.x==1 && base.y==2 && base.a==4 && base.b==5 && base.stroke_argb==0xffff0000U && base.width==3 && !base.antialias,
                "Four-integer Line did not use the current pen");
            check(colored.x==2 && colored.y==3 && colored.a==7 && colored.b==9 && colored.stroke_argb==0xff0000ffU && colored.width==1,
                "Colored four-integer Line did not use a separate pen");
            check(point.x==10 && point.y==11 && point.a==15 && point.b==16 && point.stroke_argb==0xffff0000U && point.width==3,
                "Two-Point Line coordinates differ");
            check(point_colored.x==20 && point_colored.y==21 && point_colored.a==25 && point_colored.b==26
                && point_colored.stroke_argb==0xff008000U && point_colored.width==1,"Colored two-Point Line differs");
        }
    }
    for(const auto body:{"Line(1,2)","Line(1,2,3)","Line(1,2,3,4,5)","Line(Pnt(1,2),Pnt(3,4),5)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphWPF.Line(1,2,3,4,GraphWPF.Colors.Red);GraphABC.Line(1,2,3,4);end.");
    (void)abc::compile("uses GraphWPF,GraphABC;begin Line(1,2,3,4,clRed);GraphWPF.Line(1,2,3,4,Colors.Red);end.");
    {std::vector<abc::GraphCommand> rectangles;auto rectangle_options=options;
        rectangle_options.graph=[&](const abc::GraphCommand& command,auto){if(command.kind==abc::GraphCommand::Kind::rectangle)rectangles.push_back(command);};
        const auto drawing=abc::compile("uses GraphABC;begin SetPenColor(clRed);SetPenWidth(3);SetSmoothingOff;MoveTo(100,200);"
            "DrawRectangle(20,20,10,10);DrawRectangle(30,40,40,50);Writeln(PenX,'|',PenY,'|',PenWidth);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,rectangle_options)==0 && output.str()=="100|200|3\n",
                "DrawRectangle changed the pen position or failed on reuse");}
        check(rectangles.size()==4,"GraphABC rectangle count differs");
        if(rectangles.size()==4)for(unsigned n=0;n<2;++n){
            const auto& reversed=rectangles[n*2];const auto& ordered=rectangles[n*2+1];
            check(reversed.surface==abc::GraphSurface::abc && reversed.x==10 && reversed.y==10 && reversed.a==9 && reversed.b==9
                && reversed.stroke && !reversed.fill && reversed.stroke_argb==0xffff0000U && reversed.width==3 && !reversed.antialias,
                "DrawRectangle did not normalize reversed corners or use current pen");
            check(ordered.x==30 && ordered.y==40 && ordered.a==9 && ordered.b==9 && ordered.stroke_argb==0xffff0000U,
                "DrawRectangle dimensions differ for ordered corners");
        }
    }
    for(const auto body:{"DrawRectangle(1,2,3)","DrawRectangle(1,2,3,4,clRed)","DrawRectangle(1.5,2,3,4)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphWPF.DrawRectangle(1,2,3,4,GraphWPF.Colors.Red);GraphABC.DrawRectangle(1,2,3,4);end.");
    (void)abc::compile("uses GraphWPF,GraphABC;begin DrawRectangle(1,2,3,4);GraphWPF.DrawRectangle(1,2,3,4,Colors.Red);end.");
    {std::vector<abc::GraphCommand> ellipses;auto ellipse_options=options;
        ellipse_options.graph=[&](const abc::GraphCommand& command,auto){if(command.kind==abc::GraphCommand::Kind::ellipse)ellipses.push_back(command);};
        const auto drawing=abc::compile("uses GraphABC;begin SetPenColor(clRed);SetPenWidth(3);SetSmoothingOff;MoveTo(100,200);"
            "DrawEllipse(10,10,31,31);DrawCircle(60,20,10);DrawEllipse(110,31,89,10);Writeln(PenX,'|',PenY,'|',PenWidth);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,ellipse_options)==0 && output.str()=="100|200|3\n",
                "DrawEllipse/DrawCircle changed the pen position or failed on reuse");}
        check(ellipses.size()==6,"GraphABC ellipse count differs");
        if(ellipses.size()==6)for(unsigned n=0;n<2;++n){
            const auto& first=ellipses[n*3];const auto& circle=ellipses[n*3+1];const auto& reversed=ellipses[n*3+2];
            check(first.surface==abc::GraphSurface::abc && first.x==20 && first.y==20 && first.a==10 && first.b==10
                && first.stroke && !first.fill && first.stroke_argb==0xffff0000U && first.width==3 && !first.antialias,
                "DrawEllipse bounds or pen differ");
            check(circle.x==60 && circle.y==20 && circle.a==10 && circle.b==10 && circle.stroke_argb==0xffff0000U,
                "DrawCircle did not match DrawEllipse bounds");
            check(reversed.x==99 && reversed.y==20 && reversed.a==10 && reversed.b==10,
                "DrawEllipse did not normalize reversed corners");
        }
    }
    for(const auto body:{"DrawEllipse(1,2,3)","DrawEllipse(1,2,3,4,clRed)","DrawEllipse(1.5,2,3,4)",
        "DrawCircle(1,2)","DrawCircle(1,2,3,clRed)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.DrawEllipse(1,2,3,4);GraphWPF.DrawCircle(1,2,3,Colors.Red);end.");
    {std::vector<abc::GraphCommand> fills;auto fill_options=options;
        fill_options.graph=[&](const abc::GraphCommand& command,auto){
            if((command.kind==abc::GraphCommand::Kind::rectangle || command.kind==abc::GraphCommand::Kind::ellipse) && command.fill)
                fills.push_back(command);
        };
        const auto drawing=abc::compile("uses GraphABC;begin MoveTo(100,200);Writeln(BrushColor.ToString,'|',PenColor.ToString);"
            "SetSmoothingOff;FillRectangle(20,20,10,10);SetBrushColor(clRed);FillRect(30,10,40,20);"
            "SetBrushColor(clGreen);FillEllipse(70,10,91,31);FillCircle(110,20,10);"
            "Writeln(BrushColor.ToString,'|',PenColor.ToString,'|',PenX,'|',PenY);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,fill_options)==0
                && output.str()=="Color [White]|Color [Black]\nColor [Green]|Color [Black]|100|200\n",
                "BrushColor default, independence from pen or execution reset differs");}
        check(fills.size()==8,"GraphABC fill command count differs");
        if(fills.size()==8)for(unsigned n=0;n<2;++n){
            const auto& white=fills[n*4];const auto& red=fills[n*4+1];
            const auto& ellipse=fills[n*4+2];const auto& circle=fills[n*4+3];
            check(white.surface==abc::GraphSurface::abc && white.x==10 && white.y==10 && white.a==10 && white.b==10
                && !white.stroke && white.fill && white.fill_argb==0xffffffffU && !white.antialias,
                "FillRectangle reversed bounds or default brush differ");
            check(red.x==30 && red.y==10 && red.a==10 && red.b==10 && red.fill_argb==0xffff0000U,
                "FillRect alias or current brush differs");
            check(ellipse.x==80 && ellipse.y==20 && ellipse.a==10 && ellipse.b==10 && !ellipse.stroke
                && ellipse.fill && ellipse.fill_argb==0xff008000U && !ellipse.antialias,
                "FillEllipse geometry or brush differs");
            check(circle.x==110 && circle.y==20 && circle.a==10 && circle.b==10 && circle.fill_argb==0xff008000U,
                "FillCircle geometry or brush differs");
        }
    }
    for(const auto body:{"SetBrushColor(1)","BrushColor(1)","FillRectangle(1,2,3)","FillRect(1,2,3,4,clRed)",
        "FillEllipse(1.5,2,3,4)","FillCircle(1,2)","FillCircle(1,2,3,clRed)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.FillEllipse(1,2,3,4);GraphABC.FillCircle(1,2,3);end.");
    {const auto color_state=abc::compile("uses GraphABC;begin SetBrushColor(Color.Empty);"
        "Writeln(BrushColor.IsEmpty,'|',BrushColor=ARGB(0,0,0,0));"
        "var setter:procedure(c:Color):=SetBrushColor;setter(clBlue);Writeln(BrushColor.ToString);end.");
        std::istringstream input;std::ostringstream output;
        const auto status=abc::execute(color_state,input,output);
        if(status!=0 || output.str()!="False|True\nColor [Blue]\n")std::cerr<<"BrushColor state: status="<<status<<" output="<<output.str()<<'\n';
        check(status==0 && output.str()=="False|True\nColor [Blue]\n",
            "SolidBrush Color.Empty normalization or saved SetBrushColor differs");}
    {std::vector<abc::GraphCommand> shapes;auto shape_options=options;
        shape_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==abc::GraphCommand::Kind::rectangle || command.kind==abc::GraphCommand::Kind::ellipse)
                shapes.push_back(command);
        };
        const auto drawing=abc::compile("uses GraphABC;begin SetBrushColor(clRed);SetPenColor(clBlue);SetPenWidth(1);"
            "SetSmoothingOff;MoveTo(100,200);Rectangle(20,20,10,10);Ellipse(40,10,61,31);Circle(90,20,10);"
            "Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,shape_options)==0
                && output.str()=="100|200|Color [Blue]|Color [Red]\n",
                "Combined shapes changed pen or brush state");}
        check(shapes.size()==12,"Combined shapes must fill before stroking");
        if(shapes.size()==12)for(unsigned n=0;n<2;++n){
            const auto& rect_fill=shapes[n*6];const auto& rect_stroke=shapes[n*6+1];
            check(rect_fill.x==10 && rect_fill.y==10 && rect_fill.a==9 && rect_fill.b==9
                && !rect_fill.stroke && rect_fill.fill && rect_fill.fill_argb==0xffff0000U,
                "Rectangle interior geometry or brush differs");
            check(rect_stroke.x==10 && rect_stroke.y==10 && rect_stroke.a==9 && rect_stroke.b==9
                && rect_stroke.stroke && !rect_stroke.fill && rect_stroke.stroke_argb==0xff0000ffU,
                "Rectangle border geometry or pen differs");
            for(unsigned k=2;k<6;k+=2){
                const auto& inside=shapes[n*6+k];const auto& border=shapes[n*6+k+1];
                const auto center=k==2 ? 50 : 90;
                check(inside.x==center && inside.y==20 && inside.a==10 && inside.b==10
                    && !inside.stroke && inside.fill && inside.fill_argb==0xffff0000U,
                    "Ellipse/Circle interior differs");
                check(border.x==center && border.y==20 && border.a==10 && border.b==10
                    && border.stroke && !border.fill && border.stroke_argb==0xff0000ffU,
                    "Ellipse/Circle border differs");
            }
        }
    }
    for(const auto body:{"Rectangle(1,2,3)","Rectangle(1,2,3,4,clRed)","Ellipse(1.5,2,3,4)",
        "Circle(1,2)","Circle(1,2,3,clRed)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.Rectangle(1,2,3,4);GraphABC.Ellipse(1,2,3,4);GraphABC.Circle(1,2,3);end.");
    {std::vector<abc::GraphCommand> angular;auto angular_options=options;
        angular_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==abc::GraphCommand::Kind::arc || command.kind==abc::GraphCommand::Kind::sector)
                angular.push_back(command);
        };
        const auto drawing=abc::compile("uses GraphABC;begin SetBrushColor(clRed);SetPenColor(clBlue);SetPenWidth(2);"
            "SetSmoothingOff;MoveTo(100,200);Arc(20,20,10,0,90);FillPie(60,20,10,0,90);"
            "DrawPie(100,20,10,0,90);Pie(140,20,10,0,90);"
            "Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,angular_options)==0
                && output.str()=="100|200|Color [Blue]|Color [Red]\n",
                "Angular GraphABC commands changed pen or brush state");}
        check(angular.size()==10,"Arc and pie command count differs");
        if(angular.size()==10)for(unsigned n=0;n<2;++n){
            const auto& arc=angular[n*5];const auto& fill=angular[n*5+1];
            const auto& outline=angular[n*5+2];const auto& pie_fill=angular[n*5+3];const auto& pie_outline=angular[n*5+4];
            check(arc.surface==abc::GraphSurface::abc && arc.kind==abc::GraphCommand::Kind::arc
                && arc.x==20 && arc.y==20 && arc.a==10 && arc.start_angle==0 && arc.sweep_angle==90
                && arc.stroke && !arc.fill && arc.stroke_argb==0xff0000ffU && arc.width==2 && !arc.antialias,
                "Arc bounds, angles or pen differ");
            check(fill.kind==abc::GraphCommand::Kind::sector && fill.x==60 && !fill.stroke && fill.fill
                && fill.fill_argb==0xffff0000U && fill.start_angle==0 && fill.sweep_angle==90,
                "FillPie geometry or brush differs");
            check(outline.kind==abc::GraphCommand::Kind::sector && outline.x==100 && outline.stroke && !outline.fill
                && outline.stroke_argb==0xff0000ffU,"DrawPie outline differs");
            check(pie_fill.x==140 && !pie_fill.stroke && pie_fill.fill && pie_fill.fill_argb==0xffff0000U
                && pie_outline.x==140 && pie_outline.stroke && !pie_outline.fill,
                "Pie must fill before stroking");
        }
    }
    for(const auto body:{"Arc(1,2,3,4)","FillPie(1,2,3,4,5,clRed)","DrawPie(1.5,2,3,4,5)","Pie(1,2,3)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.Arc(1,2,3,4,5);GraphABC.Pie(1,2,3,4,5);end.");
    {std::vector<abc::GraphCommand> rounded;auto rounded_options=options;
        rounded_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==abc::GraphCommand::Kind::rounded_rectangle)rounded.push_back(command);
        };
        const auto drawing=abc::compile("uses GraphABC;begin SetBrushColor(clRed);SetPenColor(clBlue);SetPenWidth(2);"
            "SetSmoothingOff;MoveTo(100,200);DrawRoundRect(20,20,10,10,6,6);"
            "FillRoundRect(30,10,50,30,8,8);RoundRect(60,10,80,30,8,8);"
            "Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,rounded_options)==0
                && output.str()=="100|200|Color [Blue]|Color [Red]\n",
                "Rounded rectangles changed pen or brush state");}
        check(rounded.size()==8,"Rounded rectangle command count differs");
        if(rounded.size()==8)for(unsigned n=0;n<2;++n){
            const auto& outline=rounded[n*4];const auto& fill=rounded[n*4+1];
            const auto& combined_fill=rounded[n*4+2];const auto& combined_outline=rounded[n*4+3];
            check(outline.surface==abc::GraphSurface::abc && outline.x==10 && outline.y==10
                && outline.a==20 && outline.b==20 && outline.corner_width==6 && outline.corner_height==6
                && outline.stroke && !outline.fill && outline.stroke_argb==0xff0000ffU && outline.width==2 && !outline.antialias,
                "DrawRoundRect corner normalization or pen differs");
            check(fill.x==30 && fill.y==10 && fill.a==50 && fill.b==30 && fill.corner_width==8
                && !fill.stroke && fill.fill && fill.fill_argb==0xffff0000U,
                "FillRoundRect geometry or brush differs");
            check(combined_fill.x==60 && combined_fill.fill && !combined_fill.stroke
                && combined_outline.x==60 && combined_outline.stroke && !combined_outline.fill,
                "RoundRect must fill before stroking");
        }
    }
    for(const auto body:{"DrawRoundRect(1,2,3,4,5)","FillRoundRect(1,2,3,4,5,6,clRed)",
        "RoundRect(1.5,2,3,4,5,6)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    error([&]{std::istringstream input;std::ostringstream output;
        abc::execute(abc::compile("uses GraphABC;begin RoundRect(1,2,3,4,0,6);end."),input,output,options);},"E_ARGUMENT");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.DrawRoundRect(1,2,3,4,5,6);GraphABC.RoundRect(1,2,3,4,5,6);end.");
    {std::vector<abc::GraphCommand> fills;auto fill_options=options;
        fill_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==abc::GraphCommand::Kind::flood_fill)fills.push_back(command);
        };
        const auto drawing=abc::compile("uses GraphABC;begin MoveTo(100,50);SetPenColor(clBlue);"
            "FloodFill(20,20,clRed);var saved:procedure(x,y:integer;c:Color):=FloodFill;"
            "saved(0,0,clGreen);Writeln(PenX,'|',PenY,'|',PenColor.ToString);end.");
        for(unsigned n=0;n<2;++n){std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,fill_options)==0
                && output.str()=="100|50|Color [Blue]\n","FloodFill changed pen state or failed on reuse");}
        check(fills.size()==4,"FloodFill command count differs");
        if(fills.size()==4)for(unsigned n=0;n<2;++n){
            check(fills[n*2].surface==abc::GraphSurface::abc && fills[n*2].x==20 && fills[n*2].y==20
                && fills[n*2].argb==0xffff0000U,"FloodFill point or color differs");
            check(fills[n*2+1].x==0 && fills[n*2+1].y==0 && fills[n*2+1].argb==0xff008000U,
                "Saved FloodFill color differs");
        }
    }
    for(const auto body:{"FloodFill(1,2)","FloodFill(1.5,2,clRed)","FloodFill(1,2,3)","FloodFill(1,2,clRed,4)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto body:{"FloodFill(-1,0,clRed)","FloodFill(0,9999,clRed)"})
        error([&]{std::istringstream input;std::ostringstream output;
            abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output,options);},"E_BOUNDS");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.FloodFill(1,2,clRed);end.");
    {
        using Kind=abc::GraphCommand::Kind;
        auto paths=options;
        std::vector<Kind> operations;
        paths.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==Kind::canvas_init || command.kind==Kind::caption)return;
            operations.push_back(command.kind);
            const auto v=command.vertices;
            check(command.surface==abc::GraphSurface::abc && !command.antialias
                && v.size()==3 && v[0].x==-5 && v[0].y==3 && v[1].x==8 && v[1].y==4
                && v[2].x==13 && v[2].y==9,"GraphABC did not preserve the path or its drawing mode");
            const auto index=(operations.size()-1)%10;
            const bool fill=index==2 || index==3 || index==7 || index==8;
            check(command.fill==fill && command.stroke!=fill
                && (fill ? command.fill_argb==0xffff0000U : command.stroke_argb==0xff0000ffU && command.width==4),
                "Path fill/stroke order or color differs");
        };
        const auto drawing=abc::compile(R"(
            uses GraphABC;
            var calls:=0;
            function Next(x,y:integer):(integer,integer);
            begin calls+=1;Result:=(x,y);end;
            begin
              SetSmoothingOff;SetPenColor(clBlue);SetPenWidth(4);SetBrushColor(clRed);
              var a:=Arr(Pnt(-5,3),Pnt(8,4),Pnt(13,9));
              var b:=Arr((-5,3),(8,4),(13,9));
              Polyline(a);DrawPolygon(b);FillPolygon(a);
              Polygon(Next(-5,3),Next(8,4),Next(13,9));
              Curve(b);DrawClosedCurve(a);FillClosedCurve(b);
              var saved:procedure(p:array of Point):=GraphABC.ClosedCurve;
              saved(a);
              Writeln(calls,'|',a[0].X,'|',a[2].Y);
            end.
        )");
        for(unsigned n=0;n<2;++n){
            operations.clear();std::istringstream input;std::ostringstream output;
            check(abc::execute(drawing,input,output,paths)==0 && output.str()=="3|-5|9\n",
                "GraphABC path arguments must be evaluated once and preserve the input");
            check(operations==std::vector<Kind>{Kind::polyline,Kind::polygon,Kind::polygon,Kind::polygon,
                Kind::polygon,Kind::curve,Kind::closed_curve,Kind::closed_curve,Kind::closed_curve,Kind::closed_curve},
                "Open or closed GraphABC path command sequence differs");
        }
    }
    for(const auto body:{"Polygon(1,2,3)","Curve((1,2),(3.5,4))","Polyline(Arr(1,2))",
        "FillClosedCurve((1,2,3),(3,4,5))","DrawPolygon(Arr(Pnt(2,3)),clRed)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    for(const auto body:{"Curve((1,2))","DrawPolygon(Arr(Pnt(1,2)))","ClosedCurve((1,2),(3,4))"})
        error([&]{std::istringstream input;std::ostringstream output;
            abc::execute(abc::compile("uses GraphABC;begin "+std::string(body)+";end."),input,output,options);},"E_ARGUMENT");
    error([&]{std::istringstream input;std::ostringstream output;
        abc::execute(abc::compile("uses GraphABC;var a:array of Point;begin Polyline(a);end."),input,output,options);},"E_NIL");
    (void)abc::compile("uses GraphABC,GraphWPF;begin GraphABC.Polygon((1,1),(3,4),(1,4));"
        "GraphWPF.Polyline(Arr(GraphWPF.Pnt(1,2),GraphWPF.Pnt(3,4)));end.");
    {
        std::istringstream input;std::ostringstream output;
        const auto props=abc::compile(R"(uses GraphABC;
            type T=record Width:integer; end;
            var calls:=0;
            function Next:integer;begin Inc(calls);Result:=7;end;
            begin
              var Window:T;Window.Width:=42;
              Pen.Width:=Next();SetPenColor(clBlue);Brush.Color:=Pen.Color;
              Writeln(Window.Width,'|',GraphABC.Window.Center.X,'|',PenWidth,'|',calls,'|',Brush.Color.ToString);
            end.)");
        check(abc::execute(props,input,output)==0 && output.str()=="42|320|7|1|Color [Blue]\n",
            "GraphABC member shadowing, single evaluation or shared state differs");
    }
    for(const auto body:{"Window.Width:=2.5","Window.Title:=1","Pen.X:=10","Pen.Y:=20",
            "Window.Center:=Pnt(0,0)","Window.Width()","Brush.Color:=17","Window.SetSize(2)","Pen.Color:=1"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    (void)abc::compile("uses GraphWPF,GraphABC;begin Window.Width:=301;GraphWPF.Window.Width:=501.5;"
        "Pen.Color:=clBlue;GraphWPF.Pen.Color:=GraphWPF.Colors.Red;var p:GraphABC.Point:=Window.Center;end.");
    (void)abc::compile("uses GraphABC,GraphWPF;begin Window.Width:=501.5;GraphABC.Window.Width:=301;"
        "GraphABC.Pen.Color:=clBlue;Pen.Color:=GraphWPF.Colors.Red;var p:GraphWPF.Point:=Window.Center;end.");
    {
        std::istringstream input;std::ostringstream output;
        auto pixel_options=options;
        unsigned writes=0;
        pixel_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind!=abc::GraphCommand::Kind::pixel_cells)return;
            const auto x=static_cast<int>(writes/480),y=static_cast<int>(writes%480);
            const auto expected=0xff000000U | (unsigned((2*x-y)&255)<<16) | (unsigned((x-3*y)&255)<<8) | unsigned((x+y)&255);
            check(command.x==x && command.y==y && command.pixels.size()==1 && command.pixels.front()==expected,
                "RGB coordinate or narrowing differs");
            ++writes;
        };
        const auto raster=abc::compile("uses GraphABC;begin for var x:=0 to Window.Width-1 do "
            "for var y:=0 to Window.Height-1 do SetPixel(x,y,RGB(2*x-y,x-3*y,x+y));end.");
        check(abc::execute(raster,input,output,pixel_options)==0 && writes==640*480,
            "SetPixel.pas must complete under the default budgets");
    }
    {
        std::istringstream input;std::ostringstream output;
        auto pixel_options=options;
        std::vector<std::uint32_t> colors;
        pixel_options.graph=[&](const abc::GraphCommand& command,auto){
            if(command.kind==abc::GraphCommand::Kind::pixel_cells)colors.push_back(command.pixels.front());
        };
        const auto channels=abc::compile(R"(uses GraphABC;
            var n:=0;
            function Next:integer;begin Inc(n);Result:=n;end;
            function RGB(a,b,c:integer):Color:=clBlue;
            begin
              PutPixel(Next(),Next(),ARGB(Next(),Next(),Next(),Next()));
              SetPixel(1,2,RGB(1,2,3));SetPixel(1,2,GraphABC.RGB(256,-1,42));
              Writeln(n);
            end.)");
        check(abc::execute(channels,input,output,pixel_options)==0 && output.str()=="6\n"
            && colors==std::vector<std::uint32_t>{0x03040506U,0xff0000ffU,0xff00ff2aU},
            "Packed pixels lost argument order, alpha, narrowing or user function identity");
    }
    {
        using Kind=abc::GraphCommand::Kind;
        std::vector<Kind> sent;
        auto frames=options;
        frames.graph=[&](const abc::GraphCommand& command,auto){
            check(command.surface==abc::GraphSurface::abc,"Window command escaped the GraphABC surface");
            sent.push_back(command.kind);
        };
        std::istringstream input;std::ostringstream output;
        const auto animation=abc::compile(R"(uses GraphABC;
            procedure Redraw;begin Writeln('local');end;
            begin
              var center:procedure:=Window.CenterOnScreen;
              var refresh:procedure:=GraphABC.Redraw;
              center();LockDrawing;Redraw;refresh();FullRedraw;GraphABC.UnlockDrawing;
              CenterWindow;Sleep(0);
            end.)");
        check(abc::execute(animation,input,output,frames)==0 && output.str()=="local\n"
            && sent==std::vector<Kind>{Kind::canvas_init,Kind::caption,Kind::center_window,Kind::lock_drawing,
                Kind::redraw,Kind::full_redraw,Kind::unlock_drawing,Kind::center_window,Kind::process_events,Kind::process_events},
            "GraphABC frame commands, priority, event processing or procedure values differ");
    }
    for(const auto body:{"LockDrawing(1)","UnlockDrawing(0)","Redraw(1)","FullRedraw(1)","Window.CenterOnScreen(1)","CenterWindow(0)"})
        error([&]{(void)abc::compile("uses GraphABC;begin "+std::string(body)+";end.");},"E_TYPE");
    if(failures)return 1;std::cout<<"GraphABC typed commands, screen/view state, paths, frames, clipping, reuse and diagnostics passed\n";return 0;
}

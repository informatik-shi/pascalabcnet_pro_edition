#include "abc/core.hpp"
#include "abc/graph_command.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

bool run_graph() {
    const auto program=abc::compile(R"(
uses GraphWPF;
var radiusCalls:=0;
function Radius: real;
begin
  Inc(radiusCalls);
  Result:=7;
end;
begin
  var sample: GraphWPF.Color:=GraphWPF.ARGB(128,12,34,56);
  Writeln(sample.A,'|',sample.R,'|',sample.G,'|',sample.B);
  var named:=Colors.DarkOrange;
  Writeln(named.R,'|',named.G,'|',named.B);
  Window.SetSize(240,160);
  GraphWPF.Window.Caption:='Графика';
  Window.Clear;
  GraphWPF.Line(10,12,100,12,Colors.Blue);
  GraphWPF.FillCircle(60,110,Radius(),sample);
  Writeln(radiusCalls);
  Window.Save('graph.png');
  Window.Close;
  Writeln('after close');
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    std::u16string caption,saved_path;
    bool geometry_ok=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        switch(command.kind){
        case Kind::resize: geometry_ok &= command.x==240 && command.y==160; break;
        case Kind::caption: caption=command.text; break;
        case Kind::save: saved_path=command.text; break;
        case Kind::clear: geometry_ok &= command.argb==0xffffffffU; break;
        case Kind::line:
            geometry_ok &= command.stroke_argb==0xff0000ffU && command.x==10 && command.b==12;
            break;
        case Kind::ellipse:
            geometry_ok &= command.fill_argb==0x800c2238U && command.x==60 && command.y==110
                && command.a==7 && command.b==7 && command.fill && !command.stroke;
            break;
        default: break;
        }
    };
    std::istringstream input;
    std::ostringstream output;
    const auto code=abc::execute(program,input,output,options);
    return code==0 && geometry_ok && output.str()=="128|12|34|56\n255|140|0\n1\n" &&
        operations==std::vector{Kind::resize,Kind::caption,Kind::clear,Kind::line,Kind::ellipse,Kind::save,Kind::close}
        && caption==u"Графика" && saved_path==u"graph.png";
}

bool reset_turtle_state(){
    const auto program=abc::compile(R"(
uses TurtleWPF;
begin
  MoveTo(100,50);
  Down;
  Forw(10);
  Hide;
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<abc::GraphCommand> poses,lines;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::turtle)poses.push_back(command);
        if(command.kind==Kind::line)lines.push_back(command);
    };
    for(int run=0;run<2;++run){
        poses.clear();
        lines.clear();
        std::istringstream input;
        std::ostringstream output;
        if(abc::execute(program,input,output,options)!=0 || poses.size()!=4 || lines.size()!=1)return false;
        const auto& initial=poses.front();
        const auto& end=poses.back();
        const auto& line=lines.front();
        if(!initial.visible || initial.x!=400 || initial.y!=300 || initial.a!=-90 || end.visible ||
            line.x!=100 || line.y!=50 || line.a!=100 || line.b!=40)return false;
    }
    return true;
}

bool reset_window_state(){
    const auto program=abc::compile(R"(
uses GraphWPF;
begin
  Writeln(Window.Width,'|',Window.Height,'|',Window.Title);
  Window.Width:=220;
  Window.Height:=150;
  Window.Title:='Холст';
  Writeln(GraphWindow.Center.X,'|',GraphWindow.Center.Y,'|',Window.Caption);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<std::pair<double,double>> sizes;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::resize)sizes.emplace_back(command.x,command.y);
    };
    for(int run=0;run<2;++run){
        sizes.clear();
        std::istringstream input;
        std::ostringstream output;
        if(abc::execute(program,input,output,options)!=0 ||
            output.str()!="800|600|Графика WPF\n110|75|Холст\n" ||
            sizes!=std::vector<std::pair<double,double>>{{220,600},{220,150}})return false;
    }
    return true;
}

bool graph3d_scene_commands(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  Window.SetSize(320,240);
  Camera.Position:=P3D(4,-5,4);
  View3D.BackgroundColor:=Colors.White;
  View3D.HideAll;
  var cube: CubeT:=Cube(0,0,0,2,DiffuseMaterial(Colors.CornflowerBlue));
  var alias: Graph3D.Object3D:=cube;
  alias.MoveBy(V3D(1,2,3));
  cube.Visible:=False;
  var p:=cube.Position;
  Writeln(p.X,'|',p.Y,'|',p.Z,'|',cube.Visible);
  View3D.Save('cube.png');
  Window.Close;
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    std::vector<abc::GraphSolid3D> solids;
    bool geometry_ok=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        if(command.kind==Kind::camera_3d)
            geometry_ok &= command.camera.position.x==4 && command.camera.position.y==-5;
        if(command.kind==Kind::box_3d)
            solids.push_back({abc::GraphSolid3D::Kind::box,command.box.center,command.box.size,command.box.argb});
        if(command.kind==Kind::update_solid_3d){
            geometry_ok &= command.solid_index==0 && command.solid.kind==abc::GraphSolid3D::Kind::box &&
                command.solid.dimensions.x==2 && command.solid.dimensions.y==2 &&
                command.solid.dimensions.z==2 && command.solid.argb==0xff6495edU;
            solids.push_back(command.solid);
        }
        if(command.kind==Kind::save_3d)
            geometry_ok &= command.text==u"cube.png";
    };
    for(int run=0;run<2;++run){
        operations.clear();
        solids.clear();
        std::istringstream input;
        std::ostringstream output;
        if(abc::execute(program,input,output,options)!=0 || !geometry_ok ||
            output.str()!="1|2|3|False\n" || solids.size()!=3)return false;
        if(operations!=std::vector{Kind::resize,Kind::camera_3d,Kind::background_3d,Kind::hide_guides_3d,
            Kind::box_3d,Kind::update_solid_3d,Kind::update_solid_3d,Kind::save_3d,Kind::close})return false;
        if(!solids[0].visible || solids[0].center.z!=0 || !solids[1].visible || solids[2].visible ||
            solids[1].center.z!=3 || solids[2].center.z!=3)return false;
    }
    return true;
}

bool reports_missing_host(){
    const auto program=abc::compile("uses GraphWPF;\nbegin\nLine(0,0,1,1);\nend.");
    std::istringstream input;
    std::ostringstream output;
    try {
        abc::execute(program,input,output);
    } catch(const abc::Error& failure){
        return failure.code=="E_UI" && failure.location.line==3 && !failure.russian.empty();
    }
    return false;
}

bool graph3d_cone_properties(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  var cylinder:=Cylinder(P3D(0,0,0),1.5,0.6,False,DiffuseMaterial(Colors.Gold));
  var tapered: TruncatedConeT:=cylinder;
  cylinder.Radius:=0.75;
  tapered.Height:=2;
  tapered.Topcap:=True;
  Writeln(cylinder.Height,'|',tapered.BaseRadius,'|',tapered.TopRadius,'|',cylinder.Topcap);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    std::vector<abc::GraphConeProfile> cones;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        correct &= command.solid.kind==abc::GraphSolid3D::Kind::truncated_cone &&
            command.solid_index==0 && command.solid.argb==0xffffd700U;
        cones.push_back(command.solid.cone);
    };
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || !correct || output.str()!="2|0.75|0.75|True\n" ||
        operations!=std::vector{Kind::truncated_cone_3d,Kind::update_solid_3d,Kind::update_solid_3d,Kind::update_solid_3d})
        return false;
    return cones[0].height==1.5 && cones[0].base_radius==0.6 && cones[0].top_radius==0.6 && !cones[0].top_cap &&
        cones[1].base_radius==0.75 && cones[1].top_radius==0.75 && cones[2].height==2 && !cones[2].top_cap && cones[3].top_cap;
}

bool graph3d_rotations(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  var cube:=Cube(0,0,0,2,DiffuseMaterial(Colors.Gold));
  var alias: Object3D:=cube;
  alias.RotateAt(V3D(0,0,2),90,P3D(1,0,0)).MoveBy(V3D(2,0,0));
  var p:=cube.Position;
  var axis:=cube.LocalAxisX;
  Writeln(Round(p.X),'|',Round(p.Y),'|',Round(axis.X),'|',Round(axis.Y),'|',Round(axis.Z));
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        if(command.kind==Kind::update_solid_3d){
            correct &= command.solid_index==0 && std::abs(command.solid.rotation.w-std::sqrt(0.5))<1e-12 &&
                std::abs(command.solid.rotation.z-std::sqrt(0.5))<1e-12 &&
                std::abs(command.solid.center.y+1)<1e-12;
        }
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && correct && output.str()=="3|-1|0|1|0\n" &&
        operations==std::vector{Kind::box_3d,Kind::update_solid_3d,Kind::update_solid_3d};
}

bool graph3d_scale(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  var cube:=Cube(0,0,0,2,DiffuseMaterial(Colors.Gold));
  var alias: Object3D:=cube.Scale(2).RotateAt(V3D(0,0,1),90,P3D(1,0,0));
  var p:=cube.Position;
  Writeln(Round(p.X),'|',Round(p.Y));
  alias.MoveTo(4,5,6).Scale(-0.5);
  p:=cube.Position;
  Writeln(Round(p.X),'|',Round(p.Y),'|',Round(cube.LocalAxisX.Y));
  alias.Scale(0).Scale(2);
  p:=cube.Position;
  Writeln(Round(p.X),'|',Round(p.Y),'|',Round(cube.LocalAxisX.Length));
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<double> scales;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::update_solid_3d)scales.push_back(command.solid.uniform_scale);
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && output.str()=="2|-2\n1|8|-1\n2|7|0\n" &&
        scales==std::vector<double>{2,2,2,-1,0,0};
}

bool graph3d_local_move(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  var cube:=Cube(0,0,0,2,DiffuseMaterial(Colors.Gold));
  cube.Rotate(V3D(0,0,1),90).Scale(2);
  cube.MoveToLocal(P3D(1,2,3));
  cube.MoveByLocal(V3D(1,-1,0));
  cube.X+=1;
  cube.MoveOnZ(-3);
  Writeln(Round(cube.X),'|',Round(cube.Y),'|',Round(cube.Z));
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<abc::GraphVector3> positions;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::update_solid_3d)positions.push_back(command.solid.center);
    };
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || output.str()!="-1|4|3\n" || positions.size()!=6)return false;
    const auto& local_target=positions[2];
    return std::abs(local_target.x+4)<1e-12 && std::abs(local_target.y-2)<1e-12 && local_target.z==6;
}

bool graph3d_camera_move(){
    const auto program=abc::compile(R"(
uses Graph3D;
begin
  Camera.Position:=P3D(3,4,0);
  Camera.Distanse:=10;
  Camera.MoveBy(1,2,3);
  Camera.LookDirection:=V3D(1,0,0);
  Camera.Rotate(V3D(0,0,2),90);
  var p:=Camera.Position;
  var direction:=Camera.LookDirection;
  Writeln(Round(p.X),'|',Round(p.Y),'|',Round(p.Z),'|',Round(direction.X),'|',Round(direction.Y));
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<abc::GraphCamera> cameras;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::camera_3d)cameras.push_back(command.camera);
    };
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || output.str()!="7|10|3|0|1\n" || cameras.size()!=5)return false;
    const auto& resized=cameras[1].position;
    return std::abs(resized.x-6)<1e-12 && std::abs(resized.y-8)<1e-12 && resized.z==0 &&
        std::abs(cameras.back().look_direction.y-1)<1e-12 &&
        cameras.front().up_direction.z==cameras.back().up_direction.z;
}

bool graph3d_triangle_points(){
    const auto program=abc::compile(R"(
uses Graph3D;
var calls: integer;
function Corner: Point3D;
begin
  Inc(calls);
  Result:=P3D(0,0,1);
end;
begin
  var face: TriangleT:=Triangle(P3D(0,0,0),P3D(1,0,0),Corner(),DiffuseMaterial(Colors.Gold));
  face.P1:=P3D(2,0,0);
  face.SetPoints(P3D(3,0,0),P3D(0,4,0),P3D(0,0,5));
  face.MoveBy(1,2,3);
  Writeln(face.P1.X,'|',face.P2.Y,'|',face.P3.Z,'|',face.Z,'|',calls);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    std::vector<abc::GraphSolid3D> solids;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        solids.push_back(command.solid);
    };
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || output.str()!="3|4|5|3|1\n" ||
        operations!=std::vector{Kind::triangle_3d,Kind::update_solid_3d,Kind::update_solid_3d,Kind::update_solid_3d})
        return false;
    return solids[0].triangle[2].z==1 && solids[1].triangle[0].x==2 &&
        solids.back().triangle[1].y==4 && solids.back().triangle[2].z==5 && solids.back().center.z==3;
}

bool graph_wpf_text(){
    const auto program=abc::compile(R"(
uses GraphWPF;
begin
  Font.Name:='Arial';
  Font.Size:=18;
  Font.Color:=Colors.Green;
  var style: FontStyle:=FontStyle.Bold;
  Font.Style:=style;
  var alignment:=Alignment.RightBottom;
  TextOut(Pnt(10,20),42,Colors.Crimson,alignment,-15);
  TextOut(10,20,'Проверка');
  Writeln(Font.Color.G);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    unsigned draws=0;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        ++draws;
        correct &= command.kind==Kind::text_out && command.x==10 && command.y==20 &&
            command.font_family==u"Arial" && command.font_size==18 && command.font_style==abc::GraphFontStyle::bold;
        if(draws==1){
            correct &= command.text==u"42" && command.argb==0xffdc143c &&
                command.text_alignment==abc::GraphTextAlignment::right_bottom && command.start_angle==-15;
        }else{
            correct &= command.text==u"Проверка" && command.argb==0xff008000 &&
                command.text_alignment==abc::GraphTextAlignment::left_top && command.start_angle==0;
        }
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && correct && draws==2 && output.str()=="128\n";
}

bool graph_wpf_drawtext(){
    const auto program=abc::compile(R"(
uses GraphWPF;
begin
  Font.Size:=20;
  DrawText(10,20,-42,55,'Текст');
  Writeln(TextWidth('Текст'),'|',TextHeight('Текст'));
end.
)");
    unsigned draws=0,measurements=0;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        ++draws;
        correct &= command.kind==abc::GraphCommand::Kind::text_out && command.x==10 && command.y==20 &&
            command.a==-42 && command.b==55 && command.text_alignment==abc::GraphTextAlignment::center;
    };
    options.graph_text_metrics=[&](const abc::GraphCommand& command,abc::SourceLocation){
        ++measurements;
        correct &= command.text==u"Текст" && command.font_family==u"Arial" && command.font_size==20;
        return abc::GraphTextMetrics{42.5,23};
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && correct && draws==1 && measurements==2 &&
        output.str()=="42.5|23\n";
}

bool graph_wpf_rect_values(){
    const auto program=abc::compile(R"(
uses GraphWPF;
begin
  var a:=GraphWPF.Rect(-2,-3,4,5);
  var b: GraphWPF.GRect:=new GRect(15,26,0,13);
  a.X+=1;
  Writeln(a.Left,'|',a.Top,'|',a.Right,'|',a.Bottom);
  Writeln(b.Left,'|',b.Top,'|',b.Right,'|',b.Bottom);
end.
)");
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output)==0 && output.str()=="-1|-3|3|2\n15|26|15|39\n";
}

bool graph_wpf_coordinates(){
    using Kind=abc::GraphCommand::Kind;
    const auto program=abc::compile(R"(
uses GraphWPF;
begin
  Window.SetSize(320,200);
  Pen.Width:=2;
  SetMathematicCoords(-4,4,false);
  Writeln(XMin,'|',XMax,'|',YMin,'|',YMax,'|',Round(Pen.Width*100));
  SetMathematicCoords(-8,8,-2,false);
  Window.SetSize(400,220);
  Writeln(XMin,'|',XMax,'|',YMin,'|',YMax,'|',Round(Pen.Width*100));
  SetStandardCoords;
  Writeln(XMin,'|',XMax,'|',YMin,'|',YMax,'|',Pen.Width);
  DrawGrid;
end.
)");
    std::vector<abc::GraphCoordinateTransform> transforms;
    unsigned resizes=0;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        if(command.kind==Kind::resize)++resizes;
        if(command.kind==Kind::coordinates)transforms.push_back(command.coordinates);
    };
    std::istringstream input;
    std::ostringstream output;
    try {
        abc::execute(program,input,output,options);
    } catch (const abc::Error& error) {
        return error.code=="E_RANGE" && resizes==2 && transforms.size()==3 &&
            transforms[0].mathematical && transforms[0].scale==40 &&
            transforms[0].origin_x==160 && transforms[0].origin_y==100 &&
            transforms[1].mathematical && transforms[1].scale==20 &&
            transforms[1].origin_x==160 && transforms[1].origin_y==160 &&
            !transforms[2].mathematical && transforms[2].scale==1 &&
            output.str()=="-4|4|-2.5|2.5|5\n-8|12|-3|8|10\n0|400|-220|0|2\n";
    }
    return false;
}

bool graph_wpf_window_helpers(){
    const auto program=abc::compile(R"(
uses GraphWPF;

var Calls:=0;
function Intensity: byte;
begin
  Calls+=1;
  Result:=125;
end;

begin
  Window.SetSize(320,200);
  var r:=Window.ClientRect;
  var g:=GraphWindow.ClientRect;
  Writeln(r.X,'|',r.Y,'|',r.Width,'|',r.Height,'|',g.Right,'|',g.Bottom);
  var mono:=GraphWPF.GrayColor(Intensity);
  var empty:=GraphWPF.EmptyColor;
  Writeln(Calls,'|',mono.A,'|',mono.R,'|',mono.G,'|',mono.B,'|',empty.A,'|',empty.R,'|',empty.G,'|',empty.B);
  Randomize(1234);
  var first:=GraphWPF.RandomColor;
  var second:=GraphWPF.clRandom;
  Writeln(first.A,'|',first.R,'|',first.G,'|',first.B,'|',second.A,'|',second.R,'|',second.G,'|',second.B);
  var p:=Window.RandomPoint(20);
  var q:=GraphWindow.RandomPoint(30);
  var v:=RandomPoint(40);
  Writeln(Round(p.X*1000),'|',Round(p.Y*1000),'|',Round(q.X*1000),'|',Round(q.Y*1000),'|',Round(v.X*1000),'|',Round(v.Y*1000));
  var points:=GraphWPF.RandomPoints(3,50);
  foreach var point in points do
    Writeln(Round(point.X*1000),'|',Round(point.Y*1000));
  Writeln(GraphWPF.RandomPoints(0).Length);
  Window.Close;
end.

)");
    abc::ExecutionOptions options;
    options.graph=[](const abc::GraphCommand&,abc::SourceLocation){};
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || output.str()!="0|0|320|200|320|200\n"
        "1|255|125|125|125|0|0|0|0\n"
        "255|102|229|81|255|242|86|242\n"
        "246238|103317|197429|73758|140171|144273\n"
        "258398|96451\n214435|118915\n178802|57452\n0\n"){
        std::cerr<<"GraphWPF client rectangle, color or seeded points differ\n"<<output.str();
        return false;
    }
    return true;
}

bool plot_wpf_series(){
    const auto program=abc::compile(R"(
uses PlotWPF;
begin
  var calls:=0;
  var chart:=new PlotWPF.LineGraphWPF(0,2,x ->
  begin
    calls+=1;
    Result:=x*x
  end);
  chart.AddLineGraph(0,2,x ->
  begin
    calls+=1;
    Result:=2-x
  end,Colors.Blue);
  chart.Title:='Функции';
  chart.PlotRect:=Rect(0,0,2,4);
  var bounds:=chart.PlotRect;
  Writeln(calls,'|',chart.Title,'|',bounds.X,'|',bounds.Y,'|',bounds.Width,'|',bounds.Height);
  var markers: BaseGraphWPF:=new MarkerGraphWPF(Arr(1.0),Arr(2.0),MarkerType.Diamond);
  markers.AddMarkerGraph(Arr(2.0),Arr(3.0),5.0);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        correct &= command.chart_index==(operations.size()>4 ? 1U : 0U);
        if(command.marker!=abc::GraphMarker::none){
            const bool first=command.kind==Kind::plot_create;
            const auto& points=command.vertices;
            correct &= points.size()==1 && command.argb==0xff00ffffU &&
                command.marker==(first ? abc::GraphMarker::diamond : abc::GraphMarker::circle) &&
                command.marker_size==(first ? 10 : 5);
            if(!points.empty())correct &= points.front().x==(first ? 1 : 2) && points.front().y==(first ? 2 : 3);
            return;
        }
        if(command.kind==Kind::plot_create || command.kind==Kind::plot_line){
            const bool first=command.kind==Kind::plot_create;
            const auto& points=command.vertices;
            correct &= points.size()==201 && command.argb==(first ? 0xffff0000U : 0xff0000ffU);
            if(points.empty())return;
            correct &= points.front().x==0 && points.front().y==(first ? 0 : 2) &&
                std::abs(points.back().x-2)<1e-12 && std::abs(points.back().y-(first ? 4 : 0))<1e-12;
        }
        if(command.kind==Kind::plot_title)correct &= command.text==u"Функции";
        if(command.kind==Kind::plot_range)correct &= command.x==0 && command.y==0 && command.a==2 && command.b==4;
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && correct &&
        operations==std::vector{Kind::plot_create,Kind::plot_line,Kind::plot_title,Kind::plot_range,
            Kind::plot_create,Kind::plot_markers} &&
        output.str()=="402|Функции|0|0|2|4\n";
}

bool plot_wpf_series_updates(){
    const auto program=abc::compile(R"(
uses PlotWPF;
begin
  var chart:=new MarkerGraphWPF(Arr(1.0),Arr(2.0),MarkerType.Box);
  var a:=chart.Graph[0];
  var b:=chart.Graph[0];
  a.ChangeData(0,2,x -> x*x);
  a.Color:=Colors.ForestGreen;
  a.Thickness:=3;
  a.MarkerType:=MarkerType.Diamond;
  Writeln(b.Color.G,'|',b.Color.R);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<Kind> operations;
    bool correct=true;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command.kind);
        correct &= command.chart_index==0 && command.series_index==0;
        if(command.kind==Kind::plot_change){
            const auto& points=command.vertices;
            correct &= points.size()==201;
            if(!points.empty())correct &= points.front().x==0 && points.front().y==0 &&
                std::abs(points.back().x-2)<1e-12 && std::abs(points.back().y-4)<1e-12;
        }
        if(command.kind==Kind::plot_color)correct &= command.argb==0xff228b22U;
        if(command.kind==Kind::plot_thickness)correct &= command.width==3;
        if(command.kind==Kind::plot_marker)correct &= command.marker==abc::GraphMarker::diamond;
    };
    std::istringstream input;
    std::ostringstream output;
    return abc::execute(program,input,output,options)==0 && correct &&
        operations==std::vector{Kind::plot_create,Kind::plot_change,Kind::plot_color,Kind::plot_thickness,Kind::plot_marker} &&
        output.str()=="139|34\n";
}

bool rejects_invalid_paths(){
    const std::pair<std::string_view,std::string_view> fixtures[]{
        {"uses GraphWPF;\nvar points: array of Point;\nbegin\nPolygon(points);\nend.","E_NIL"},
        {"uses GraphWPF;\nbegin\nPolyLine(new Point[0]);\nend.","E_BOUNDS"},
        {"uses GraphWPF;\nbegin\nvar box:=Rect(0,0,-1,1);\nend.","E_RANGE"},
    };
    for(const auto& [source,code]:fixtures){
        const auto program=abc::compile(source);
        std::istringstream input;
        std::ostringstream output;
        bool submitted=false;
        abc::ExecutionOptions options;
        options.graph=[&](const abc::GraphCommand&,abc::SourceLocation){submitted=true;};
        try {
            abc::execute(program,input,output,options);
        } catch(const abc::Error& failure){
            if(failure.code==code && !failure.russian.empty() && !submitted)continue;
        }
        return false;
    }
    return true;
}

bool rejects_invalid_plot_series(){
    const auto program=abc::compile("uses PlotWPF;\nbegin\n  var chart:=new LineGraphWPF(Arr(1.0),Arr(2.0));\n"
        "  var row:=chart.Graph[1];\n  Writeln(row.Color.R);\nend.");
    std::istringstream input;
    std::ostringstream output;
    abc::ExecutionOptions options;
    options.graph=[](const abc::GraphCommand&,abc::SourceLocation){};
    try {
        abc::execute(program,input,output,options);
    }catch(const abc::Error& failure){
        return failure.code=="E_BOUNDS" && failure.location.line==4 &&
            failure.russian.find("PlotWPF")!=std::string::npos;
    }
    return false;
}

bool plot_wpf_grid_commands(){
    const auto program=abc::compile(R"(
uses PlotWPF;
begin
  var grid:=new GridWPF(2,2,7);
  grid.Rows:=3;
  grid.Rows:=0;
  grid.InternalMargin:=6.5;
  new LineGraphWPF(|1.0,2|,|2.0,3|);
  var child:=new GridWPF(1,2);
  new LineGraphWPF(Arr(1.0),Arr(2.0));
  Writeln(grid.Rows,'|',grid.Columns,'|',grid.InternalMargin,'|',child.InternalMargin);
end.
)");
    using Kind=abc::GraphCommand::Kind;
    std::vector<abc::GraphCommand> operations;
    abc::ExecutionOptions options;
    options.graph=[&](const abc::GraphCommand& command,abc::SourceLocation){
        operations.push_back(command);
        operations.back().vertices={};
    };
    std::istringstream input;
    std::ostringstream output;
    if(abc::execute(program,input,output,options)!=0 || output.str()!="3|2|6.5|5\n" || operations.size()!=5)return false;
    const auto& parent=operations[0];
    const auto& resize=operations[1];
    const auto& first=operations[2];
    const auto& grid=operations[3];
    const auto& second=operations[4];
    return parent.kind==Kind::plot_grid_create && !parent.plot_grid && parent.grid_rows==2 &&
        parent.grid_columns==2 && resize.kind==Kind::plot_grid_resize && resize.plot_grid==0 &&
        resize.grid_rows==3 && first.kind==Kind::plot_create && first.plot_grid==0 && first.grid_margin==6.5 &&
        grid.kind==Kind::plot_grid_create && grid.plot_grid==0 && grid.grid_columns==2 &&
        second.kind==Kind::plot_create && second.plot_grid==1 && second.grid_margin==5;
}

} // namespace

int main(){
    try {
        if(run_graph() && reset_turtle_state() && reset_window_state() && graph3d_scene_commands()
            && graph3d_cone_properties() && graph3d_rotations() && graph3d_scale() && graph3d_local_move()
            && graph3d_camera_move() && graph3d_triangle_points() && graph_wpf_text() && graph_wpf_drawtext()
            && graph_wpf_rect_values() && graph_wpf_coordinates() && graph_wpf_window_helpers()
            && plot_wpf_series() && plot_wpf_series_updates() &&
            reports_missing_host() && rejects_invalid_paths()
            && rejects_invalid_plot_series() && plot_wpf_grid_commands())return 0;
        std::cerr<<"GraphWPF command, color or diagnostic differs\n";
    } catch(const abc::Error& e){
        std::cerr<<abc::format_diagnostic(e,"GraphWPF fixture");
    }
    return 1;
}

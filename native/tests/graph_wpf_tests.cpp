#include "abc/core.hpp"
#include "abc/graph_command.hpp"

#include <iostream>
#include <sstream>
#include <string>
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

} // namespace

int main(){
    try {
        if(run_graph() && reports_missing_host())return 0;
        std::cerr<<"GraphWPF command, color or diagnostic differs\n";
    } catch(const abc::Error& e){
        std::cerr<<abc::format_diagnostic(e,"GraphWPF fixture");
    }
    return 1;
}

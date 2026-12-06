uses GraphWPF,LinearAlgebraML;
type Dot=GraphWPF.Point;Arrow=GraphWPF.Vector;
var calls:=0;
function Text:string;
begin Write('S');Inc(calls);Result:='3,4';end;
begin
  var pointParser:string->Dot:=Dot.Parse;var vectorParser:string->Arrow:=Arrow.Parse;
  var p:=pointParser('1,2');var v:=vectorParser('5 6');Writeln(p.X,'|',p.Y,'|',v.X,'|',v.Y);
  var inferred:=GraphWPF.Vector.Parse;v:=inferred(Text());Writeln(v.X,'|',v.Y,'|',calls);
  var Point:=17;var Vector:=19;
  p:=GraphWPF.Point.Parse('7,8');v:=GraphWPF.Vector.Parse('9,10');
  Writeln(Point,'|',Vector,'|',p.X,'|',p.Y,'|',v.X,'|',v.Y);
  var first:string->Dot:=Dot.Parse;var second:string->Dot:=GraphWPF.Point.Parse;
  Writeln(first.Equals(second),'|',first=second);
Window.Close;
end.

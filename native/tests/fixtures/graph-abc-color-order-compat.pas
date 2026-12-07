uses GraphABC,GraphWPF;
type Drawing=GraphABC.Color;Media=GraphWPF.Color;
begin
  var a:Drawing:=GraphABC.RGB(1,2,3);var b:Media:=GraphWPF.RGB(1,2,3);
  Writeln(a,'|',b);
  var selected:Color:=GraphWPF.RGB(4,5,6);Writeln(selected);
end.

uses GraphWPF,GraphABC;
begin
  var selected:Color:=GraphABC.RGB(4,5,6);Writeln(selected);
  var a:GraphWPF.Color:=GraphWPF.RGB(1,2,3);var b:GraphABC.Color:=GraphABC.RGB(1,2,3);
  Writeln(a,'|',b);
end.

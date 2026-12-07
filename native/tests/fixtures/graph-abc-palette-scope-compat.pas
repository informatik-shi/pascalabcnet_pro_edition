uses GraphABC;
type Holder=record clRed:integer end;
function clRed:integer;
begin Result:=23;end;
begin
  Writeln(clRed,'|',GraphABC.clRed);
  var clBlue:=17;Writeln(clBlue,'|',GraphABC.clBlue);
  var defaultWindowWidth:=7;Writeln(defaultWindowWidth,'|',GraphABC.defaultWindowWidth);
  begin
    var GraphABC:Holder;GraphABC.clRed:=31;Writeln(GraphABC.clRed);
  end;
end.
uses GraphABC;
var startup:=clMoneyGreen;
procedure Paint;
begin clMoneyGreen:=clRed;end;
function ReadColor:Color;
begin Result:=GraphABC.clMoneyGreen;end;
begin
  var reader:()->Color:=ReadColor;var closure:()->Color:=()->clMoneyGreen;
  Writeln(startup);Paint;Writeln(reader());Writeln(closure());
  begin
    var clMoneyGreen:=17;Writeln(clMoneyGreen);Writeln(GraphABC.clMoneyGreen);
  end;
  GraphABC.clMoneyGreen:=ARGB(4,5,6,7);Writeln(reader());Writeln(closure());
end.
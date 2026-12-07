uses GraphABC;
const red=clRed;
var calls:=0;
function Make:Color;
begin calls+=1;Result:=ARGB(4,5,6,7);end;
procedure Show(const c:Color);
begin Writeln(c.GetHashCode);end;
begin
  var c:=RGB(1,2,3);var saved:()->integer:=c.GetHashCode;c:=clBlue;
  Writeln(saved(),'|',c.GetHashCode,'|',red.GetHashCode);
  var box:object:=c;c:=clRed;Writeln(box.GetHashCode,'|',c.GetHashCode);
  var getter:()->integer:=Make().GetHashCode;Writeln(calls,'|',getter(),'|',calls);
  Writeln(Make().GetHashCode,'|',calls);Show(clTransparent);
  var colors:=Arr(clFuchsia,clMagenta);Writeln(colors[0].GetHashCode,'|',colors[1].GetHashCode);
  var empty:Color;Writeln(empty.GetHashCode);
end.
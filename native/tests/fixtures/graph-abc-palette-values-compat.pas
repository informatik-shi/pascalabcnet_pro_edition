uses GraphABC;
const red=clRed;blue:GraphABC.Color=GraphABC.clBlue;another=red;
type WidthRange=0..defaultWindowWidth;
begin
  Writeln(red,'|',blue,'|',another,'|',red=another);
  Writeln(clFuchsia=clMagenta,'|',clFuchsia.ToArgb=clMagenta.ToArgb,'|',clRed=RGB(255,0,0));
  Writeln(clTransparent,'|',clTransparent.A,'|',clTransparent.Name,'|',clTransparent.IsKnownColor);
  var empty:Color;Writeln(empty,'|',empty=clTransparent);
  var index:WidthRange:=640;Writeln(defaultWindowWidth,'|',GraphABC.defaultWindowHeight,'|',index);
end.
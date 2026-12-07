uses GraphABC;
begin
  var c:=RGB(1,2,3);
  Writeln(c,'|',c.ToString,'|',c.Name,'|',c.ToArgb);
  Writeln(c.A,'|',c.R,'|',c.G,'|',c.B,'|',GetAlpha(c),'|',GetRed(c),'|',GetGreen(c),'|',GetBlue(c));
  Writeln(c.IsEmpty,'|',c.IsKnownColor,'|',c.IsNamedColor,'|',c.IsSystemColor);
  c:=ARGB(4,5,6,7);Writeln(c,'|',c.Name,'|',c.ToArgb);
  Writeln(RedColor(12),'|',GreenColor(13),'|',BlueColor(14));
  var empty:Color;Writeln(empty,'|',empty.Name,'|',empty.IsEmpty,'|',empty.ToArgb);
  Writeln(empty=ARGB(0,0,0,0));
  var factory:(byte,byte,byte)->Color:=RGB;c:=factory(8,9,10);Writeln(c);
  Randomize(123);c:=clRandom;Writeln(c,'|',Random(255));
end.
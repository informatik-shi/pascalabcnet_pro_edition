uses GraphWPF;
begin
  var c:=RGB(1,2,3);var empty:Color;
  Writeln(c,'|',c.ToString,'|',empty.ToString);
  var text:()->string:=c.ToString;c.R:=9;Writeln(text(),'|',c);
  Writeln(ARGB(0,255,255,255),'|',object(c).ToString);
Window.Close;
end.

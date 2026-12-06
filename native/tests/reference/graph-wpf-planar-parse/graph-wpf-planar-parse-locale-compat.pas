uses GraphWPF;
begin
  var parse:string->Point:=Point.Parse;
  SetDecimalSeparator(',');
  var p:=Point.Parse('1.5,2.5');var v:=Vector.Parse('1.5 2.5');
  Writeln(p.X=1.5,'|',v.Y=2.5);
  SetDecimalSeparator('::');p:=parse('3.5,4.5');Writeln(p.X=3.5,'|',p.Y=4.5);
  SetDecimalSeparator('.');p:=parse('5.5,6.5');Writeln(p.X=5.5,'|',p.Y=6.5);
Window.Close;
end.

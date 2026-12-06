uses GraphWPF;
begin
  var p:=Pnt(1.25,2.5);var v:=Vect(3.5,4.25);
  var pointText:()->string:=p.ToString;var vectorText:()->string:=v.ToString;
  p.X:=9;v.Y:=8;Writeln(pointText(),'|',vectorText(),'|',p.ToString,'|',v.ToString);
  var points:=Arr(p,Pnt(3,4));
  SetDecimalSeparator(',');
  Writeln(points);
  Writeln(points.JoinToString('|'));
  Writeln(object(p),'|',object(p).ToString);
  SetDecimalSeparator('::');Writeln(p,'|',p.ToString);
  SetDecimalSeparator('.');

Window.Close;
end.

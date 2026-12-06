uses GraphWPF;
begin
  var p:=Pnt(1.25,2.5);var v:=Vect(1.25,2.5);
  Writeln(p,'|',v);
  Writeln(p.ToString,'|',v.ToString);
  Writeln(object(p),'|',object(v));
  Writeln(object(p).ToString,'|',object(v).ToString);
  Writeln(Arr(p),'|',Arr(v));
  SetDecimalSeparator(',');
  Writeln(p,'|',v);
  Writeln(p.ToString,'|',v.ToString);
  SetDecimalSeparator('.');

Window.Close;
end.

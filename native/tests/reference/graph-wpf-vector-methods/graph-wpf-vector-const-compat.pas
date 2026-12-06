uses GraphWPF;
procedure Change(const v:Vector);
begin
  v.Normalize;
  Writeln(v.X,'|',v.Y);
end;
begin
  var v:=Vect(3,4);Change(v);Writeln(v.X,'|',v.Y);
Window.Close;
end.

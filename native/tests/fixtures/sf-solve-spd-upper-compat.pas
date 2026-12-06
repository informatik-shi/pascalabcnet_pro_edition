uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  foreach var lower in Arr(0.0,1.0,-1.0) do begin
    var a:=new Matrix(2,2);a[0,0]:=4;a[1,1]:=9;a[0,1]:=real.NaN;a[1,0]:=lower;
    var b:=new Vector(Arr(1.0,2.0));
    Writeln('nan-upper|',a.IsSymmetric,'|',SolveSPD(a,b),'|',a,'|',b);
  end;
  foreach var upper in Arr(-1e-12,0.0,1e-12) do begin
    var a:=new Matrix(2,2);a[0,0]:=4;a[1,1]:=9;a[0,1]:=upper;
    Writeln('tolerance|',a.IsSymmetric,'|',SolveSPD(a,new Vector(Arr(1.0,2.0))));
  end;
  var empty:=new Matrix(0,0);var missing:Vector;
  Writeln('empty|',SolveSPD(empty,new Vector(0)));
end.
uses LinearAlgebraML;
begin
 var m:=new Matrix(2,2);
 m[0,1]:=real.NaN;m[1,0]:=1;Writeln(m.IsSymmetric,'|',m.IsSymmetric(0),'|',m.IsSymmetric(-1));
 m[0,1]:=real.PositiveInfinity;m[1,0]:=real.PositiveInfinity;Writeln(m.IsSymmetric());
 m[1,0]:=1;Writeln(m.IsSymmetric(0),'|',m.IsSymmetric(real.PositiveInfinity),'|',m.IsSymmetric(real.NaN));
 m[0,1]:=0;m[1,0]:=-0.0;Writeln(m.IsSymmetric(0),'|',m.IsSymmetric(-1),'|',m.IsSymmetric(real.NegativeInfinity),'|',m.IsSymmetric(real.NaN));
 m[0,0]:=real.NaN;m[1,1]:=real.PositiveInfinity;Writeln(m.IsSymmetric());
end.

uses LinearAlgebraML;
function sentinel(n:integer:=7):integer:=n;
begin
 Writeln(sentinel());
 var m:=Matrix.Identity(2);
 Writeln(m.IsSymmetric,'|',m.IsSymmetric(),'|',m.IsSymmetric(0));
 m[0,1]:=0.5e-12;
 Writeln(m.IsSymmetric,'|',m.IsSymmetric(0),'|',m.IsSymmetric(1e-10));
 m[0,1]:=2e-12;Writeln(m.IsSymmetric());
 var saved:real->boolean:=m.IsSymmetric;
 Writeln(saved(0),'|',saved(1e-10));
 m[1,0]:=2e-12;Writeln(saved(0));
 var empty:=new Matrix(0,0);var single:=new Matrix(1,1);var nonsquare:=new Matrix(0,2);
 Writeln(empty.IsSymmetric,'|',single.IsSymmetric(-1),'|',nonsquare.IsSymmetric(real.NaN));
 var receiver:=m;var captured:real->boolean:=receiver.IsSymmetric;receiver:=new Matrix(1,2);
 Writeln(captured(0),'|',receiver.IsSymmetric());
end.

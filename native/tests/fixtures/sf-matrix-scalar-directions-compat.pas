uses LinearAlgebraML;
begin
 var a:=new Matrix(1,1);a[0,0]:=3;
 var x0:byte:=2;Writeln(a*x0);
 var x1:shortint:=2;Writeln(a*x1);
 var x2:word:=2;Writeln(a*x2);
 var x3:smallint:=2;Writeln(a*x3);
 var x4:integer:=2;Writeln(a*x4);
 Writeln(x4*a);
 var x5:longword:=2;Writeln(a*x5);
 var x6:int64:=2;Writeln(a*x6);
 var x7:uint64:=2;Writeln(a*x7);
 var x8:single:=2;Writeln(a*x8);
 var x9:real:=2;Writeln(a*x9);
 Writeln(x9*a);
end.

uses LinearAlgebraML;
type Columns=function(params colIndices:array of integer):array of Vector;
begin
 var m:=new Matrix(2,2);m[0,0]:=1;m[0,1]:=2;m[1,0]:=3;m[1,1]:=4;
 var select:Columns:=m.Cols;
 Writeln(select(1,0));Writeln(select());
 m[0,0]:=9;Writeln(select(Arr(0)));
end.

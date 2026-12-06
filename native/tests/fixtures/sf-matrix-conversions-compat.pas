uses LinearAlgebraML;
function SumFirst(value:Matrix):real:=value[0,0];
begin
 var rectangular:=new real[1,2];rectangular[0,0]:=3;var vectors:=Arr(new Vector(Arr(1,2)),new Vector(Arr(3,4)));
 var jagged:=Arr(Arr(1.0,2.0),Arr(3.0));var integers:=Arr(Arr(5,6),Arr(7));
 var first:Matrix:=rectangular;var second:Matrix:=vectors;var third:Matrix:=jagged;var fourth:Matrix:=integers;
 rectangular[0,0]:=99;vectors[0][0]:=99;jagged[0][0]:=99;integers[0][0]:=99;Writeln(first,'|',second,'|',third,'|',fourth);
 Writeln(SumFirst(rectangular),'|',SumFirst(vectors),'|',SumFirst(jagged),'|',SumFirst(integers));
 Writeln(Matrix(jagged),'|',LinearAlgebraML.Matrix(integers));
end.

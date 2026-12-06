uses LinearAlgebraML;
begin
 var a:Matrix:=Arr(Arr(1.0,2.0),Arr(3.0,4.0));var x:=new Vector(Arr(2,3));
 Writeln(a*Arr(2,3));
 var wide:int64:=2147483648;Writeln(a*wide);
end.

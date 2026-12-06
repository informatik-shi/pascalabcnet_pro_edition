uses LinearAlgebraML;
type RealRow=array of real;RealRows=array of RealRow;IntRow=array of integer;IntRows=array of IntRow;
var calls:=0;
function Source:RealRows;begin Write('S');calls+=1;Result:=Arr(Arr(1.0,2.0),Arr(3.0));end;
function IntegerSource:IntRows;begin Write('I');calls+=1;Result:=Arr(Arr(4,5),Arr(6));end;
function Returned:Matrix:=IntegerSource;
function First(value:Matrix):real:=value[0,0];
begin
 var value:Matrix:=Source;Writeln('|',calls,'|',value);
 var consume:Matrix->real:=First;Writeln('|',consume(IntegerSource),'|',calls);
 Writeln(Returned,'|',calls);
end.

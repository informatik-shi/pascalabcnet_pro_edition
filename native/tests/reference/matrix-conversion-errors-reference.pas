uses LinearAlgebraML;
type RealRow=array of real;IntRow=array of integer;
procedure Check(f:()->Matrix);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
begin
 var missingReal:array of array of real;var missingInteger:array of array of integer;
 Check(()->begin Result:=missingReal;end);Check(()->begin Result:=missingInteger;end);
 var realRows:=new RealRow[1];var intRows:=new IntRow[1];
 Check(()->begin Result:=realRows;end);Check(()->begin Result:=intRows;end);
 var emptyReal:=new RealRow[0];var emptyInteger:=new IntRow[0];
 Check(()->begin Result:=emptyReal;end);Check(()->begin Result:=emptyInteger;end);
 var boxed:Object:=new real[1,1];Check(()->Matrix(boxed));
end.

uses LinearAlgebraML;
begin
 var v:=new Vector(Arr(1.2345678901234567,-0.0000123456789,real.NaN,real.PositiveInfinity));
 foreach var digits in Arr(-1,0,1,3,6,15,17,99,100,MaxInt) do
 begin Writeln(digits,'|',v.ToString(digits));end;
 var empty:=new Vector(0);Writeln('empty|',empty.ToString(MaxInt));
end.

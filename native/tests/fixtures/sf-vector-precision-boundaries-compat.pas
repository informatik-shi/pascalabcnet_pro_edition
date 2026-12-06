uses LinearAlgebraML;
begin
 var v:=new Vector(Arr(-1234.5,-2.5,-0.5,-0.0,0.5,2.5,1234.5));
 foreach var digits in Arr(-MaxInt-1,-1010,-100,-10,-1,0,1,16,17,18,20,99,100,101,110,1000,1010,1001,10000,1000000000) do Writeln(digits,'|',v.ToString(digits));
 var powers:=new Vector(Arr(1e17,1e20,1e98,1e99,1e100,1e-5,1.2345678901234567));
 foreach var digits in Arr(0,15,16,17,18,20,99) do Writeln(digits,'|',powers.ToString(digits));
end.

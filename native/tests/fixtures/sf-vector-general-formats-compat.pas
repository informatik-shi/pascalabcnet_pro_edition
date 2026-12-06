uses LinearAlgebraML;
begin
 var value:=new Vector(Arr(-2.5,0.5,1.2345678901234567));
 foreach var format in Arr('G1','G17','G100','G-1','g03','G00099') do begin Vector.DefaultStringFormat:=format;Writeln(format,'|',value);end;
end.

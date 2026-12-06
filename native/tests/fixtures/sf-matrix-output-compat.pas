uses LinearAlgebraML;
begin
 var data:=new real[1,3];data[0,0]:=real.PositiveInfinity;data[0,1]:=real.NaN;data[0,2]:=1.2345678901234567;var value:=new Matrix(data);
 Writeln(value);Writeln(value.ToString);Writeln(new Matrix(0,3),'|',new Matrix(2,0));
end.

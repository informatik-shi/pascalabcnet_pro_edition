uses LinearAlgebraML;
function Factory:Vector;begin Write('F');Result:=new Vector(Arr(1.25,2.5));end;
begin
 var v:=new Vector(Arr(2.4999999999999996,2.5000000000000004,1.2499999999999998,1.25));
 Writeln(v.ToString(1),'|',v.ToString(2),'|',v.ToString(15),'|',v.ToString(16));
 var value:=Factory;var format:integer->string:=value.ToString;var same:integer->string:=value.ToString;Writeln('|',format(1),'|',format=same);
 value[0]:=3.5;Vector.DefaultStringFormat:='F1';Writeln(format(1),'|',value.ToString,'|',value.ToString(0));
end.

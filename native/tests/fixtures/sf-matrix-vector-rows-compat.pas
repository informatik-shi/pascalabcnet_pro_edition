uses LinearAlgebraML;
begin
 var first:=new Vector(Arr(1,2));var second:=new Vector(Arr(3,4));var rows:=Arr(first,second);var value:=new Matrix(rows);first[0]:=9;rows[1]:=new Vector(Arr(8,8));Writeln(value.RowCount,'|',value.ColCount,'|',value[0,0],'|',value[1,1]);
 var aliasValue:=value;aliasValue[1,0]:=7;Writeln(value[1,0],'|',Object(value)=Object(aliasValue));
end.

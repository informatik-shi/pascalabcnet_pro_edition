uses LinearAlgebraML;
begin
 var data:=new real[2,3];data[0,1]:=2.5;data[1,2]:=7;
 var value:=new Matrix(data);data[0,1]:=99;Writeln(value.RowCount,'|',value.ColCount,'|',value[0,1],'|',value[1,2]);
 var live:=value.Data;live[0,0]:=3;value[1,0]:=4;Writeln(value[0,0],'|',live[1,0],'|',Object(live)=Object(value.Data),'|',Object(live)=Object(data));
 var copy:=value.ToArray2D;var clone:=value.Clone;copy[0,0]:=9;clone[0,1]:=8;Writeln(value[0,0],'|',value[0,1],'|',copy[0,0],'|',clone[0,1]);
 var zeroRows:=new Matrix(0,3);var zeroCols:=new Matrix(2,0);Writeln(zeroRows.RowCount,'|',zeroRows.ColCount,'|',zeroCols.RowCount,'|',zeroCols.ColCount);
 Writeln(value,'|',value.GetType.Name,'|',value.GetType.Namespace,'|',value.GetType.BaseType.Name);
 foreach var propertyValue in value.GetType.GetProperties do Writeln(propertyValue.Name,'|',propertyValue.PropertyType.Name,'|',propertyValue.GetIndexParameters.Length,'|',propertyValue.CanWrite);
end.

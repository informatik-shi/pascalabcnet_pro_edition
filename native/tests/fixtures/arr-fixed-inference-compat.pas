program ArrFixedInference;
type FixedValues=array[1..2] of integer;
begin
 var value:FixedValues;value[1]:=3;value[2]:=4;
 var resultValue:=Arr(value);
 Writeln(resultValue.GetType.GetElementType.Name,'|',resultValue.Length,'|',resultValue);
end.

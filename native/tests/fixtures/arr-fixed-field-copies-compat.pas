program ArrFixedFieldCopies;
var calls:integer;
function Next:integer;begin Inc(calls);Result:=calls;end;
type Item=record public n:integer:=Next();end;
FixedValues=array[1..2] of Item;
begin
 var value:FixedValues;Writeln(calls,'|',value[1].n,'|',value[2].n);
 var resultValue:=Arr(value);Writeln(calls,'|',resultValue[0].n,'|',resultValue[1].n);
end.

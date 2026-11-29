program TypedFactoryErrors;
type FixedValues=array[1..2] of integer;
WrappedValues=record data:FixedValues;end;
var calls:=0;
function InputName:string;begin calls+=1;Result:='typed-factory-refused.dat';end;
begin
  try var data:=CreateFile&<WrappedValues>(InputName,Encoding.UTF8);except on e:Exception do Writeln(e.GetType.Name,'|',calls);end;
  try var data:=CreateFile&<integer>('typed-factory-codec.dat',Encoding.UTF8);except on e:Exception do Writeln(e.GetType.Name);end;
end.
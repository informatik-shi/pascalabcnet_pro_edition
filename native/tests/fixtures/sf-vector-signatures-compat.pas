uses LinearAlgebraML;
function Duplicate(value:Vector):Vector := value.Clone;
type Holder=class
  value:Vector;
  constructor Create(input:Vector);begin value:=Duplicate(input);end;
end;
begin
  var original:=new Vector(Arr(4,5));var instance:=new Holder(original);instance.value[0]:=7;
  Writeln(original,'|',instance.value,'|',Duplicate(original));
  Writeln(typeof(Vector).GetProperty('DefaultStringFormat')=nil);
end.

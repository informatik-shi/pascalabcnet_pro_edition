uses LinearAlgebraML;
function ConvertValue(values:array of integer):Vector := values;
function Describe(value:Object):string := 'object';
function Describe(value:Vector):string := 'vector';
function Describe(value:array of integer):string := 'array';
function Prefer(value:Object):string := 'object';
function Prefer(value:Vector):string := 'vector';
begin
  var raw:=Arr(1,2);var value:Vector:=raw;raw[0]:=9;Writeln(value,'|',raw);
  var doubles:=Arr(1.5,2.5);value:=doubles;doubles[0]:=7;Writeln(value,'|',doubles);
  Writeln(ConvertValue(Arr(3,4)));Writeln(Describe(Arr(1)),'|',Prefer(Arr(1)),'|',Prefer(Arr(1.0)));
  var callback:Vector->Vector:=v->v.Clone;Writeln(callback(Arr(5,6)));
  var missing:Vector:=nil;Writeln(missing=nil);
end.

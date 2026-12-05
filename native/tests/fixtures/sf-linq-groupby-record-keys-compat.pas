uses SF,System.Linq;
var trace:string;
type KeyData=record(System.IEquatable<KeyData>)
public value,calls:integer;
constructor(number:integer);begin value:=number;end;
function GetHashCode:integer;override;begin Inc(calls);trace+='H';Result:=0;end;
function Equals(other:KeyData):boolean;begin Inc(calls);trace+='E';Result:=value=other.value;end;
end;
begin
  foreach var entry in Arr(1,2,1).GroupBy(number->new KeyData(number)) do Writeln(entry.Key.value,'|',entry.Key.calls,'|',entry.ToArray);
  Writeln(trace);
end.
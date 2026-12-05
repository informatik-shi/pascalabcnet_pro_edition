uses SF,System.Linq;
var trace:string;
type KeyData=class
public number:integer;
constructor(value:integer);begin number:=value;end;
function GetHashCode:integer;override;begin trace+= 'H'+number.ToString+';';Result:=0;end;
function Equals(other:Object):boolean;override;begin var key:=KeyData(other);trace+='E'+number.ToString+':'+key.number.ToString+';';Result:=number=key.number;end;
end;
begin
  var data:=Arr(1,2,1,3,2,4,5,6,7,8,1);
  var groups:=data.GrBy(value->begin trace+='S'+value.ToString+';';Result:=new KeyData(value);end);
  Writeln(trace='');foreach var entry in groups do Write(entry.Key.number,':',entry.Count,';');Writeln;
  Writeln(trace);
end.
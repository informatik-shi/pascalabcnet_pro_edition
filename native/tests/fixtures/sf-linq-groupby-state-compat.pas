uses SF,System.Linq;
var trace:string;data:array of integer;selector:integer->integer;
function Source:array of integer;begin trace+='S';Result:=data;end;
function SelectorFactory:integer->integer;begin trace+='F';Result:=selector;end;
begin
  data:=Arr(1,2,3);selector:=value->begin trace+='C';Result:=value mod 2;end;
  var groups:=Source().GroupBy(SelectorFactory());Writeln(trace);selector:=value->99;data[0]:=4;
  foreach var entry in groups do Writeln(entry.Key,'|',entry.ToArray);Writeln(trace);
end.
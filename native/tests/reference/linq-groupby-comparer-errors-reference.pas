uses System.Collections.Generic;
var trace:string;data:array of integer;selector:integer->integer;
function Source:array of integer;begin trace+='S';Result:=data;end;
function SelectorFactory:integer->integer;begin trace+='F';Result:=selector;end;
function ComparerFactory:IEqualityComparer<integer>;begin trace+='C';Result:=nil;end;
begin
  try Source().GroupBy(SelectorFactory(),ComparerFactory());except on e:System.Exception do Writeln(trace,'|',e.GetType.Name);end;
  trace:='';data:=Arr(1);
  try Source().GroupBy(SelectorFactory(),ComparerFactory());except on e:System.Exception do Writeln(trace,'|',e.GetType.Name);end;
end.

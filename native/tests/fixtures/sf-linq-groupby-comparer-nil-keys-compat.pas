uses System.Collections.Generic;
var trace:string;
type MergePolicy=class(IEqualityComparer<string>)
public function GetHashCode(value:string):integer;begin trace+='H';Result:=0;end;
function Equals(a,b:string):boolean;begin trace+='E';Result:=True;end;
end;
begin
  var missing:string:=nil;var policy:=new MergePolicy;
  foreach var entry in Arr(missing,'aa','bb').GroupBy(value->value,policy) do Writeln(entry.Key=nil,'|',entry.Count);Writeln(trace);
  trace:='';foreach var entry in Arr('aa',missing,'bb').GroupBy(value->value,policy) do Writeln(entry.Key=nil,'|',entry.Count);Writeln(trace);
end.

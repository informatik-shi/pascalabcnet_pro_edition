uses System.Collections.Generic;
var trace:string;
type LengthPolicy=class(IEqualityComparer<string>)
public
  function GetHashCode(value:string):integer;begin trace+='H';Result:=0;end;
  function Equals(a,b:string):boolean;
  begin
    trace+='E';
    if (a=nil) or (b=nil) then Result:=(a=nil) and (b=nil)
    else Result:=a.Length=b.Length;
  end;
end;
begin
  var missing:string:=nil;var data:=Arr('aa','BB',missing,'ccc',missing,'dd');
  var policy:=new LengthPolicy;var groups:=data.GroupBy(value->value,policy);
  Writeln('created|',trace);foreach var entry in groups do Writeln(entry.Key=nil,'|',entry.Key,'|',entry.ToArray);Writeln(trace);
  Writeln(data.GroupBy(value->value,nil).Count);
  var defaultPolicy:IEqualityComparer<string>;
  Writeln(data.GroupBy(value->value,defaultPolicy).Count);
  Writeln(data.GroupBy(value->value,EqualityComparer&<string>.Default).Count);
  Writeln(data.GroupBy&<string,integer>(value->begin if value=nil then Result:=-1 else Result:=value.Length;end,EqualityComparer&<integer>.Default).Count);
end.

uses System.Collections.Generic;
var trace:string;data:array of integer;
type Policy=class(IEqualityComparer<integer>)
public modulus:integer;
constructor(value:integer);begin modulus:=value;end;
function GetHashCode(value:integer):integer;begin trace+='H';Result:=value mod modulus;end;
function Equals(a,b:integer):boolean;begin trace+='E';Result:=a mod modulus=b mod modulus;end;
end;
var chosen:Policy;
function Source:array of integer;begin trace+='S';Result:=data;end;
function SelectorFactory:integer->integer;begin trace+='F';Result:=x->begin trace+='K';Result:=x;end;end;
function ComparerFactory:IEqualityComparer<integer>;begin trace+='C';Result:=chosen;end;
begin
  data:=Arr(1,2,3);chosen:=new Policy(2);
  var captured:=chosen;var groups:=System.Linq.Enumerable.GroupBy(Source(),SelectorFactory(),ComparerFactory());Writeln(trace);
  chosen:=new Policy(10);captured.modulus:=3;
  foreach var entry in groups do Writeln(entry.Key,'|',entry.ToArray);Writeln(trace);
  trace:='';captured.modulus:=2;foreach var entry in groups do Writeln(entry.Key,'|',entry.ToArray);Writeln(trace);
end.

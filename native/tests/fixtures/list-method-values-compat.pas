program ListMethodValuesCompatibility;
uses System;
var calls:integer;
var target:List<integer>;
function GetTarget:List<integer>;
begin calls+=1;Result:=target end;
begin
 target:=new List<integer>;
 var original:=target;
 var appendValue:integer->():=GetTarget.Add;
 var alias:=appendValue;
 var another:integer->():=target.Add;
 appendValue(7);alias(8);
 Writeln(calls,'|',target.Count,'|',target[0],'|',target[1]);
 Writeln(appendValue=alias,'|',appendValue=another);
 target:=new List<integer>;appendValue(9);
 Writeln(original.Count,'|',target.Count,'|',calls);
 var inferred:=original.Add;inferred(10);Writeln(original.Count);
end.

program ListMethodScopeCompatibility;
function MakeAppender(values:List<integer>):integer->();
begin Result:=values.Add end;
function MakePredicate(values:List<integer>):integer->boolean;
begin Result:=values.Contains end;
begin
 var values:=new List<integer>;
 var original:=values;
 var appendValue:=MakeAppender(values);
 var predicateValue:=MakePredicate(values);
 Arr(1,2,3).ForEach(appendValue);Writeln(values.Count);
 var selected:=Arr(0,2,4).Where(predicateValue).ToArray;
 Writeln(selected.Length,'|',selected[0]);
 values:=nil;appendValue(4);
 Writeln(original.Count,'|',predicateValue(4));
end.

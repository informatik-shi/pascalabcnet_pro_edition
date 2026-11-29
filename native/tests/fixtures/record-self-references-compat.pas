program RecordSelfReferences;
type Counter=record
 public n:integer;
 constructor Create(value:integer);begin n:=value;end;
 procedure Replace(value:integer);
 function ReadThenReplace(value:integer):integer;
end;
procedure ReplaceValue(var target:Counter;value:integer);
begin target:=new Counter(value);end;
procedure Counter.Replace(value:integer);
begin ReplaceValue(Self,value);end;
function Counter.ReadThenReplace(value:integer):integer;
begin Result:=n;ReplaceValue(Self,value);end;
begin
 var value:=new Counter(3);value.Replace(7);Writeln(value.n);
 Writeln(value.ReadThenReplace(11),'|',value.n);
 var saved:integer->integer:=value.ReadThenReplace;
 value.n:=100;Writeln(saved(20),'|',saved(30),'|',value.n);
end.

var trace:string;
function Next:integer;begin trace:=trace+'A';Result:=3;end;
type Choice=class
 public constructor Create(value:integer);begin trace:=trace+'I';end;
 constructor Create(value:string);begin trace:=trace+'S';end;
 end;
 VarChoice=class
 public constructor Create(var value:integer);begin Inc(value);end;
 constructor Create(value:string);begin Writeln('text|',value);end;
 end;
 Reversed=record
 public n:integer;
 constructor Create(value:integer);begin n:=value;end;
 constructor Create();begin n:=8;end;
 end;
begin var first:=new Choice(Next());Writeln(trace);var n:=5;var second:=new VarChoice(n);Writeln(n);var third:=new VarChoice('x');var recordValue:Reversed;Writeln(recordValue.n);end.
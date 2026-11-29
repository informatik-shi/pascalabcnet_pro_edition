program ArraysRecordOutput;
uses Arrays;
type Value=record
 public n:integer;
 function ToString:string;override;begin Write('<',n,'>');Result:='R'+n.ToString;end;
 end;
begin var first,second:Value;first.n:=1;second.n:=2;var a:=Arr(first,second);Write('A:');Arrays.WriteArray&<Value>(a,'|');Writeln(':end');Writeln(first.ToString);var boxed:Object:=first;Writeln(boxed.ToString);end.
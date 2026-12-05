uses System;
type Choice=(A,B);Plain=record value:integer;end;
begin
  var choices:=Arr(A,B);Writeln(choices.Min,'|',choices.Max);Writeln(choices.Min&<Choice>,'|',choices.Max&<Choice>);
  var objects:=Arr(Object(3),Object(1));Writeln(objects.Min,'|',objects.Max);
  var empty:=new Object[0];Writeln(empty.Min=nil,'|',empty.Max=nil);
  try var values:=new Choice[0];Writeln(values.Min);except on e:Exception do Writeln('emptyEnum:',e.GetType.Name);end;
  try var missing:array of Object;Writeln(missing.Min);except on e:Exception do Writeln('nilObject:',e.GetType.Name);end;
  var item:Plain;item.value:=7;var one:=Arr(item);Writeln(one.Min.value);
  try var values:=Arr(item,item);Writeln(values.Min.value);except on e:Exception do Writeln('record:',e.GetType.Name);end;
end.
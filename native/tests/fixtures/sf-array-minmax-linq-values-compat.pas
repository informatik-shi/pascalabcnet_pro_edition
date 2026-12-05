uses System;
type Choice=(A,B);Plain=record value:integer;end;EmptyClass=class end;
begin
  var choices:=Arr(A,B);Writeln(choices.Min,'|',choices.Max);Writeln(choices.Min&<Choice>,'|',choices.Max&<Choice>);
  var objects:=Arr(Object(3),Object(1));Writeln(objects.Min,'|',objects.Max);
  var empty:=new Object[0];Writeln(empty.Min=nil,'|',empty.Max=nil);
  var absent:Object;var references:=Arr(absent,Object(3),absent,Object(1));Writeln(references.Min,'|',references.Max);
  var nulls:=Arr(absent,absent);Writeln(nulls.Min=nil,'|',nulls.Max=nil);
  var item:Plain;item.value:=7;var one:=Arr(item);Writeln(one.Min.value,'|',one.Max.value);
  var entry:=new EmptyClass;var same:=Arr(entry,entry);Writeln(same.Min=entry,'|',same.Max=entry);
end.
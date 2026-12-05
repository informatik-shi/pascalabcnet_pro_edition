uses System;
type Choice=(A,B);Plain=record value:integer;end;EmptyClass=class end;
begin
  try var missing:array of Object;Writeln(missing.Min);except on e:Exception do Writeln('nilMin:',e.GetType.Name);end;
  try var missing:array of Object;Writeln(missing.Max);except on e:Exception do Writeln('nilMax:',e.GetType.Name);end;
  try var empty:=new Choice[0];Writeln(empty.Min);except on e:Exception do Writeln('emptyEnumMin:',e.GetType.Name);end;
  try var empty:=new Choice[0];Writeln(empty.Max);except on e:Exception do Writeln('emptyEnumMax:',e.GetType.Name);end;
  try var empty:=new Plain[0];Writeln(empty.Min.value);except on e:Exception do Writeln('emptyRecordMin:',e.GetType.Name);end;
  try var empty:=new Plain[0];Writeln(empty.Max.value);except on e:Exception do Writeln('emptyRecordMax:',e.GetType.Name);end;
  try var first,second:Plain;var values:=Arr(first,second);Writeln(values.Min.value);except on e:Exception do Writeln('recordMin:',e.GetType.Name);end;
  try var first,second:Plain;var values:=Arr(first,second);Writeln(values.Max.value);except on e:Exception do Writeln('recordMax:',e.GetType.Name);end;
  try var values:=Arr(new EmptyClass,new EmptyClass);Writeln(values.Min);except on e:Exception do Writeln('classMin:',e.GetType.Name);end;
  try var values:=Arr(new EmptyClass,new EmptyClass);Writeln(values.Max);except on e:Exception do Writeln('classMax:',e.GetType.Name);end;
end.
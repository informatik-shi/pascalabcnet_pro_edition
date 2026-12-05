program IndexListErrorsReference;
uses System;
begin
  var missing:List<integer>;var empty:=new List<integer>;var values:=new List<integer>(Arr(1,2));
  try Writeln(missing.LastIndexMin);except on e:Exception do Writeln('nil:',e.GetType.Name);end;
  try Writeln(empty.LastIndexMin);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try Writeln(empty.LastIndexMax(-1));except on e:Exception do Writeln('emptyFirst:',e.GetType.Name);end;
  try Writeln(values.LastIndexMin(-1));except on e:Exception do Writeln('indexLow:',e.GetType.Name);end;
  try Writeln(values.LastIndexMax(2));except on e:Exception do Writeln('indexHigh:',e.GetType.Name);end;
  var emptyArray:=new integer[0];
  try Writeln(emptyArray.LastIndexMin);except on e:Exception do Writeln('arrayEmpty:',e.GetType.Name);end;
end.
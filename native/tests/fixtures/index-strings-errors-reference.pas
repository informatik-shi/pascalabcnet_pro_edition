program IndexStringsErrorsReference;
uses SF,System;
begin
  var a:array of string:=(nil,'a');var l:=new List<string>(a);
  try Writeln('short:',a.LastIndexMin);except on e:Exception do Writeln('short:',e.GetType.Name);end;
  try Writeln('arrayBack:',a.LastIndexMin);except on e:Exception do Writeln('arrayBack:',e.GetType.Name);end;
  try Writeln('listBack:',l.LastIndexMin);except on e:Exception do Writeln('listBack:',e.GetType.Name);end;
  a[0]:='a';a[1]:=nil;l:=new List<string>(a);
  try Writeln('arrayForward:',a.IndexMin);except on e:Exception do Writeln('arrayForward:',e.GetType.Name);end;
  try Writeln('listForward:',l.IndexMin);except on e:Exception do Writeln('listForward:',e.GetType.Name);end;
end.
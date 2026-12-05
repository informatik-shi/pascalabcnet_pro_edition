program SFJoinErrorsReference;
uses SF;
begin
  var values:array of integer;var words:array of string;var text:string:=nil;var boxed:Object;
  try Writeln(values.ToS);except on e:Exception do Writeln('ToS:',e.GetType.Name);end;
  try Writeln(values.ToS(','));except on e:Exception do Writeln('ToSSeq:',e.GetType.Name);end;
  try Writeln(values.JtS);except on e:Exception do Writeln('JtS:',e.GetType.Name);end;
  try Writeln(values.Str);except on e:Exception do Writeln('Str:',e.GetType.Name);end;
  try Writeln(words.Concat);except on e:Exception do Writeln('Concat:',e.GetType.Name);end;
  try Writeln(text.ToS);except on e:Exception do Writeln('Text:',e.GetType.Name);end;
  try Writeln(boxed.ToS);except on e:Exception do Writeln('Object:',e.GetType.Name);end;
  var present:=Arr(1,2);Writeln(present.JtS(nil));
end.
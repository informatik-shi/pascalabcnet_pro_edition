program SFIndexErrorsReference;
uses SF;
begin
  var missing:array of integer;var empty:=new integer[0];var values:=Arr(1,2);
  try Writeln(missing.IMin);except on e:Exception do Writeln('nil:',e.GetType.Name);end;
  try Writeln(empty.IMin);except on e:Exception do Writeln('empty:',e.GetType.Name);end;
  try Writeln(empty.IndexMax(-1));except on e:Exception do Writeln('emptyFirst:',e.GetType.Name);end;
  try Writeln(values.IndexMin(-1));except on e:Exception do Writeln('indexLow:',e.GetType.Name);end;
  try Writeln(values.IndexMax(2));except on e:Exception do Writeln('indexHigh:',e.GetType.Name);end;
  var words:=new string[2];words[0]:='a';
  try Writeln(words.IMin);except on e:Exception do Writeln('nilCandidate:',e.GetType.Name);end;
end.
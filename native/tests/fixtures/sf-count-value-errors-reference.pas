program SFCountValueErrorsReference;
uses SF,System;
begin
  var missing:array of integer;var empty:=new integer[0];
  try Writeln(missing.Cnt(2));except on e:Exception do Writeln('valueSource:',e.GetType.Name);end;
  try Writeln(missing.CountOf(2));except on e:Exception do Writeln('countOfSource:',e.GetType.Name);end;
  Writeln(empty.Cnt(2),'|',empty.CountOf(2));
  var words:array of string:=('aa',nil,nil);
  try Writeln(words.Cnt(nil));except on e:Exception do Writeln('nilLiteral:',e.GetType.Name);end;
end.
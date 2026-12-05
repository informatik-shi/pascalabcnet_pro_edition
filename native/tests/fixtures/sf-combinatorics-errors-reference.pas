program SFCombinatoricsErrorsReference;
uses SF,System;
begin
  var missing:array of integer;var missingSeq:sequence of integer;var text:string:=nil;
  try var q:=missing.Prm;Writeln('arrayPrm:created');except on e:Exception do Writeln('arrayPrm:',e.GetType.Name);end;
  try var q:=missing.Cmb(2);Writeln('arrayCmb:created');except on e:Exception do Writeln('arrayCmb:',e.GetType.Name);end;
  try var q:=missingSeq.Prm;except on e:Exception do Writeln('seqPrm:',e.GetType.Name);end;
  try var q:=missingSeq.Cmb(2);except on e:Exception do Writeln('seqCmb:',e.GetType.Name);end;
  try var q:=text.Prm;except on e:Exception do Writeln('string:',e.GetType.Name);end;
  try var q:=missing.Cart(-1);Writeln('power:created');except on e:Exception do Writeln('power:',e.GetType.Name);end;
  try var r:=missing.Cart(-1).First;except on e:Exception do Writeln('powerFirst:',e.GetType.Name);end;
  var empty:=new integer[0];Writeln(empty.Prm.Take(1).Count);
  try var r:=empty.Prm.ToArray;except on e:Exception do Writeln('emptyPrm:',e.GetType.Name);end;
end.
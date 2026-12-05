program SFDictionaryErrorsReference;
uses SF,System;
var keyCalls,valueCalls:integer;
function Key(x:integer):integer;
begin Inc(keyCalls);Result:=1;end;
function Value(x:integer):integer;
begin Inc(valueCalls);Result:=x;end;
begin
  var a:=Arr(1,2);var missing:array of integer;var keySelector:integer->integer;var valueSelector:integer->integer;
  try var d:=missing.ToD(Key);except on e:Exception do Writeln('source:',e.GetType.Name);end;
  try var d:=a.ToD(keySelector);except on e:Exception do Writeln('key:',e.GetType.Name);end;
  try var d:=a.ToD(Key,valueSelector);except on e:Exception do Writeln('value:',e.GetType.Name);end;
  try var d:=a.ToD(Key,Value);except on e:Exception do Writeln('duplicate:',e.GetType.Name,'|',keyCalls,'|',valueCalls);end;
  var textKey:integer->string:=x->nil;
  try var d:=a.ToD(textKey,Value);except on e:Exception do Writeln('nilKey:',e.GetType.Name,'|',valueCalls);end;
end.
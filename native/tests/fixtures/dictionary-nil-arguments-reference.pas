program DictionaryNilArgumentsReference;
uses System;
function NilText(x:integer):string;
begin Write(x);Result:=nil;end;
function Value(x:string):integer;
begin Write('V');Result:=1;end;
begin
  var d:=new Dictionary<string,integer>;var key:string:=nil;
  try var x:=d.ContainsKey(key);except on e:Exception do Writeln('contains:',e.GetType.Name);end;
  try var x:=d[key];except on e:Exception do Writeln('get:',e.GetType.Name);end;
  try var x:=d.Remove(key);except on e:Exception do Writeln('remove:',e.GetType.Name);end;
  try d.Add(key,1);except on e:Exception do Writeln('add:',e.GetType.Name);end;
  try var x:=Seq(1,2).Select(NilText).EachCount;except on e:Exception do Writeln('count:',e.GetType.Name);end;
  try var x:=Seq(1,2).Select(NilText).Each(Value);except on e:Exception do Writeln('each:',e.GetType.Name);end;
  var empty:=new integer[0];var selector:integer->integer;
  try var x:=empty.ToDictionary(selector);except on e:Exception do Writeln('selector:',e.GetType.Name);end;
  var missing:array of integer;
  try var x:=missing.ToDictionary(x->x);except on e:Exception do Writeln('source:',e.GetType.Name);end;
end.
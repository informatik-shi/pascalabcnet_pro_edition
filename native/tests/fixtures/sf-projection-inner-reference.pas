program SFProjectionInnerReference;
uses SF,System;
begin
  var flat:integer->sequence of integer:=x->nil;var q:=Arr(1,2).SelM(flat);Writeln('created');
  try var result:=q.ToArray;except on e:Exception do Writeln('inner:',e.GetType.Name);end;
end.
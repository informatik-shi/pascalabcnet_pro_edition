program SFPrintFreeReference;
uses SF,System;
begin
  Pr('text');SF.Pr(7);Pr(1,'x',True);SF.Prln('end',2);Prln;
  var values:array of Object:=Arr(Object(1),Object('x'),nil);Pr(values);Writeln('|');Prln(values);Pr(Object(values));Writeln('|');
  var empty:=new Object[0];Pr(empty);Writeln('|');Prln(empty);
  Pr(nil);Writeln('|');
  var missing:array of Object;
  Prln(nil);
end.
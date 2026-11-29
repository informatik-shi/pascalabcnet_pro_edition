program ScalarInstanceHashErrors;
uses System;
begin
 var missing:string:=nil;
 try var value:=missing.GetHashCode();except on failure:Exception do Writeln('direct|',failure.GetType.Name);end;
 try var method:()->integer:=missing.GetHashCode;Writeln('bound');except on failure:Exception do Writeln('saved|',failure.GetType.Name);end;
end.
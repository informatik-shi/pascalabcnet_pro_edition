program ScalarEqualsErrors;
uses System;
begin
 var missing:string:=nil;
 try var value:=missing.Equals(nil);except on failure:Exception do Writeln('direct|',failure.GetType.Name);end;
 try var method:string->boolean:=missing.Equals;Writeln('bound');except on failure:Exception do Writeln('typed|',failure.GetType.Name);end;
 try var method:Object->boolean:=missing.Equals;Writeln('bound');except on failure:Exception do Writeln('object|',failure.GetType.Name);end;
end.
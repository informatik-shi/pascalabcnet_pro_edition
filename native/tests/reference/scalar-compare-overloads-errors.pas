program CompareErrors;
uses System;
begin
 var number:=1;var wrong:Object:=1.0;
 try var result:=number.CompareTo(wrong);except on failure:Exception do Writeln('number|',failure.GetType.Name);end;
 var text:string:='a';var letter:char:='a';
 var textCompare:Object->integer:=text.CompareTo;
 try var result:=textCompare(letter);except on failure:Exception do Writeln('character|',failure.GetType.Name);end;
 var missing:string:=nil;
 try var result:=missing.CompareTo(nil);except on failure:Exception do Writeln('direct|',failure.GetType.Name);end;
 try var method:Object->integer:=missing.CompareTo;Writeln('bound');except on failure:Exception do Writeln('saved|',failure.GetType.Name);end;
end.
program FloatingParseErrors;
uses System;
begin
 foreach var text in Arr&<string>(nil,'bad','1e9999') do begin
   try var small:=Single.Parse(text);except on failure:Exception do Writeln('Single|',failure.GetType.Name);end;
   try var wide:=Double.Parse(text);except on failure:Exception do Writeln('Double|',failure.GetType.Name);end;
 end;
end.
begin
 var action:procedure:=nil;
 var repeated:=action*1;
 Write('created|');
 try repeated();except on e:Exception do Writeln(e.GetType.Name);end;
end.
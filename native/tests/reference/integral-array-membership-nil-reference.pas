begin
 var a:array of integer;
 try Writeln(1 in a);except on e:Exception do Writeln(e.GetType.Name);end;
end.
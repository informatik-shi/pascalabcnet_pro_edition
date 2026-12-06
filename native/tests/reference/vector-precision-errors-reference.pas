uses LinearAlgebraML;
begin
 var missing:Vector;
 try Write('A');var format:integer->string:=missing.ToString;Write('B');Writeln(format(1));except on e:Exception do Writeln('|',e.GetType.Name);end;
 try missing.ToString(1);except on e:Exception do Writeln(e.GetType.Name);end;
end.

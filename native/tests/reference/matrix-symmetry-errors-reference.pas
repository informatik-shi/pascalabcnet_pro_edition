uses LinearAlgebraML;
procedure capture(value:Matrix);
begin
 var saved:real->boolean:=value.IsSymmetric;
end;
begin
 var missing:Matrix;
 try missing.IsSymmetric;except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 try capture(missing);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
end.

uses LinearAlgebraML;
begin
  var empty:=new Vector(0);var value:=new Vector(Arr(1,2));var missing:Vector;
  try empty.Mean;except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try empty.Average;except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try empty.Min;except on e:System.Exception do Writeln(e.GetType.Name);end;
  try empty.Max;except on e:System.Exception do Writeln(e.GetType.Name);end;
  try value.Dot(empty);except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try value.Dot(nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try missing.Sum;except on e:System.Exception do Writeln(e.GetType.Name);end;
end.

uses MLUtilsABC,LinearAlgebraML;
begin
  try LabelsToInts(nil);except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try IntsToLabels(nil);except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try CheckSameLength(nil,nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try CheckSameLength(new Vector(0),nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try CheckSameLength(new Vector(1),new Vector(2));except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  foreach var value in Arr(0.5,1.0+2e-12,2147483648.0,real.NaN,real.PositiveInfinity) do
    try Writeln(LabelsToInts(new Vector(Arr(value))));except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
end.

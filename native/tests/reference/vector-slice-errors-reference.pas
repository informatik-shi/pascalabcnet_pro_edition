uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(1,2));var missing:Vector;
  foreach var args in Arr((-1,-1),(0,-1),(3,0),(1,2),(MaxInt,1)) do
    try Writeln(value.Slice(args.Item1,args.Item2));except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try Writeln((new Vector(Arr(2.0,1.5))).ToIntArray);except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try Writeln(missing.Slice(-1,0));except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try Writeln(missing.Head(-1));except on e:System.Exception do Writeln(e.GetType.Name,'|',e.Message);end;
end.

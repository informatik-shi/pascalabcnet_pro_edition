uses LinearAlgebraML;
begin
  try var v:=new Vector(-1);except on e:System.Exception do Writeln(e.GetType.Name);end;
  var reals:array of real;var ints:array of integer;
  try var v:=new Vector(reals);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try var v:=new Vector(ints);except on e:System.Exception do Writeln(e.GetType.Name);end;
  var value:=new Vector(1);
  try Writeln(value[-1]);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try value[1]:=7;except on e:System.Exception do Writeln(e.GetType.Name);end;
  Vector.DefaultStringFormat:='Q3';
  try Writeln(value);except on e:System.Exception do Writeln(e.GetType.Name);end;
end.

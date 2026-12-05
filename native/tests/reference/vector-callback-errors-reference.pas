uses LinearAlgebraML;
begin
  var value:=new Vector(Arr(1,2));var missing:Vector;var predicate:real->boolean;
  try value.Apply(nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try value.SubvectorBy(nil);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try value.SubvectorBy(Arr(-1));except on e:System.Exception do Writeln(e.GetType.Name);end;
  var empty:=new Vector(0);Writeln(empty.Indices(predicate).ToArray.Length);
  var query:=value.Indices(predicate);Writeln('created');
  try Writeln(query.ToArray);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try missing.Indices(predicate);except on e:System.Exception do Writeln(e.GetType.Name);end;
end.

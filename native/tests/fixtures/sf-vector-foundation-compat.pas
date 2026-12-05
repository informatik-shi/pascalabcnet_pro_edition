uses LinearAlgebraML;
begin
  var raw:=Arr(1.23456,0.000123456,1e15,-0.0);var value:=new Vector(raw);raw[0]:=99;
  Writeln(value.Length,'|',value.Data);Writeln(value);
  Writeln(value.GetType.Name,'|',value.GetType.Namespace,'|',value.GetType.FullName,'|',TypeToTypeName(value.GetType));
  value.Data[0]:=2;var copied:=value.ToArray;copied[0]:=9;Writeln(value[0],'|',copied);
  var cloned:=value.Clone;cloned[0]:=8;Writeln(value[0],'|',cloned[0]);
  Writeln(Vector.DefaultStringFormat);Vector.DefaultStringFormat:='F1';Writeln(value);
end.

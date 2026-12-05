uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(3,4));var normalized:=values.Normalized;
  Writeln(values,'|',normalized,'|',Object(values)<>Object(normalized));
  Writeln(Object(values.Normalize)=Object(values),'|',values);
  foreach var raw in Arr(Arr(real.NaN,2.0),Arr(real.PositiveInfinity,2.0),Arr(1e-300,1e-300),Arr(-0.0,0.0)) do begin
    var current:=new Vector(raw);current.Normalize;Writeln(current);
  end;
  var empty:=new Vector(0);Writeln(Object(empty.Normalize)=Object(empty),'|',Object(empty.Normalized)<>Object(empty));
end.

uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(3,4));
  Writeln(values.Sum,'|',values.Mean,'|',values.Average,'|',values.Dot(values),'|',values.Norm2,'|',values.Norm,'|',values.Min,'|',values.Max);
  var empty:=new Vector(0);Writeln(empty.Sum,'|',empty.Norm2,'|',empty.Norm);
  foreach var raw in Arr(Arr(real.NaN,2.0),Arr(2.0,real.NaN),Arr(real.PositiveInfinity,real.NegativeInfinity)) do begin
    var current:=new Vector(raw);Writeln(current.Sum,'|',current.Norm2,'|',current.Norm,'|',current.Min,'|',current.Max);
  end;
end.

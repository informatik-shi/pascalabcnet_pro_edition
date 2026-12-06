uses GraphWPF;
function Number(v:real):string;
begin
  if real.IsNaN(v) then Result:='NaN'
  else if real.IsPositiveInfinity(v) then Result:='+Infinity'
  else if real.IsNegativeInfinity(v) then Result:='-Infinity'
  else Result:=Round(v,10).ToString('G17');
end;
begin
  var zero:=0.0;var negativeZero:=-zero;
  var values:=Arr(Vect(1,0),Vect(-1,0),Vect(0,1),Vect(0,-1),Vect(0,0),Vect(negativeZero,negativeZero),Vect(1e200,1e200),Vect(1e-200,1e-200),Vect(real.PositiveInfinity,0),Vect(real.NaN,1));
  for var i:=0 to values.Length-1 do for var j:=0 to values.Length-1 do begin
    var angle:=Vector.AngleBetween(values[i],values[j]);
    Writeln(i,'|',j,'|',Number(angle),'|',real.IsNegativeInfinity(1.0/angle));
  end;
Window.Close;
end.

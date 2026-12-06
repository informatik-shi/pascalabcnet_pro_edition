uses GraphWPF;
type Pair=GraphWPF.Vector;
var calls:=0;
function Number(v:real):string;
begin
  if real.IsNaN(v) then Result:='NaN'
  else if real.IsPositiveInfinity(v) then Result:='+Infinity'
  else if real.IsNegativeInfinity(v) then Result:='-Infinity'
  else Result:=v.ToString('G17');
end;
procedure Show(v:Vector);
begin Writeln(Number(v.X),'|',Number(v.Y));end;
function Make:Vector;
begin Inc(calls);Write('M');Result:=Vect(3,4);end;
begin
  var a:=Vect(3,4);var b:=Vect(-2,5);
  Writeln(Vector.Multiply(a,b),'|',Pair.CrossProduct(a,b),'|',GraphWPF.Vector.Determinant(a,b),'|',Round(Vector.AngleBetween(a,b),10));
  Show(Vector.Add(a,b));Show(Vector.Subtract(a,b));Show(Vector.Multiply(a,2));Show(Vector.Multiply(2,a));Show(Vector.Divide(a,10));
  var p:=Vector.Add(a,Pnt(10,20));Writeln(p.X,'|',p.Y);
  Writeln(Vector.AngleBetween(Vect(1,0),Vect(0,1)),'|',Vector.AngleBetween(Vect(1,0),Vect(0,-1)));
  Writeln(Number(Vector.AngleBetween(Vect(0,0),Vect(1,0))));
  Writeln(Number(Vector.AngleBetween(Vect(1e200,0),Vect(1e200,1e200))));
  Writeln(Number(Vector.AngleBetween(Vect(real.NaN,0),Vect(1,0))));
  foreach var factor in Arr(1.0,1e200,minreal,0.0,real.PositiveInfinity,real.NaN) do begin
    var v:=Vect(3*factor,4*factor);v.Normalize;Show(v);
  end;
  a.Negate;Show(a);a.Normalize();Show(a);
  Make().Normalize();Writeln(calls);
  var saved:procedure:=a.Negate;a:=Vect(10,20);saved();Show(a);
  var savedNormalize:procedure:=a.Normalize;savedNormalize();Show(a);
Window.Close;
end.

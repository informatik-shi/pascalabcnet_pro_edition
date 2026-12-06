uses GraphWPF;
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
function LeftVector:Vector;
begin Inc(calls);Write('L');Result:=Vect(2,3);end;
function RightVector:Vector;
begin Inc(calls);Write('R');Result:=Vect(5,7);end;
begin
  var v:GraphWPF.Vector:=new GraphWPF.Vector(3,4);
  Show(v);Writeln(v.Length,'|',v.LengthSquared);
  Show(v.Norm);Show(v.Ortog);
  Show(v+Vect(1,2));Show(v-Vect(1,2));Show(v*2);Show(2*v);Show(v/10);
  Writeln(v*Vect(2,-1));
  var p:=Pnt(2,5);var q:=Pnt(6,1);Show(q-p);
  var moved:=p+v;var movedBack:=p-v;var reversed:=v+p;
  Writeln(moved.X,'|',moved.Y,'|',movedBack.X,'|',movedBack.Y,'|',reversed.X,'|',reversed.Y);
  p+=v;Writeln(p.X,'|',p.Y);v:=v*2;v:=v/10;Show(v);
  var changed:=v;changed.X:=99;Show(v);Show(changed);
  Show(LeftVector()+RightVector());Writeln(calls);
  Writeln(LeftVector()*RightVector(),'|',calls);
  Writeln(LeftVector()=RightVector(),'|',calls);
  Writeln(LeftVector()<>RightVector(),'|',calls);
  var nan:=Vect(real.NaN,1);Writeln(nan=nan,'|',nan<>nan);
  var np:=Pnt(real.NaN,1);Writeln(np=np,'|',np<>np);
  Show(Vect(0,0).Norm);Show(Vect(1e200,0).Norm);Show(Vect(1e-200,0).Norm);
  Show(Vect(1,0)/0.0);
  var z:=Vect(0.0,0.0);var nz:=z*(-1.0);
  Writeln(real.IsNegativeInfinity(1.0/nz.X),'|',real.IsNegativeInfinity(1.0/nz.Y));
  Window.Close;
end.

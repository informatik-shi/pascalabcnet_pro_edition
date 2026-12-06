uses Graph3D;
var pointCalls,vectorCalls: integer;

function Origin: Point3D;
begin
  Inc(pointCalls);
  Result:=P3D(1,2,3);
end;

function Shift: Vector3D;
begin
  Inc(vectorCalls);
  Result:=V3D(2,3,4);
end;

begin
  var a:=P3D(1,2,3);
  var b: Graph3D.Point3D:=new Graph3D.Point3D(4,6,3);
  var delta:=b-a;
  var c:=a+V3D(-1,2,5);
  var size:=Sz3D(2,3,4);
  Writeln(a.X,'|',a.Y,'|',a.Z);
  Writeln(delta.X,'|',delta.Y,'|',delta.Z,'|',delta.Length);
  Writeln(c.X,'|',c.Y,'|',c.Z);
  Writeln(size.X,'|',size.Y,'|',size.Z);
  var scaled:=2*delta/4;
  Writeln(scaled.X,'|',scaled.Y,'|',scaled.Z,'|',Graph3D.V3D(1,2,2).LengthSquared);
  var shifted:=Origin()+Shift();
  Writeln(shifted.X,'|',shifted.Y,'|',shifted.Z,'|',pointCalls,'|',vectorCalls);
end.

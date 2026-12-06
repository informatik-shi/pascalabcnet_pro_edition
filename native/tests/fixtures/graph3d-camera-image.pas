uses Graph3D;
var calls: integer;

function Shift: Vector3D;
begin
  Inc(calls);
  Result:=V3D(0.2,-0.1,0.2);
end;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  Camera.Distanse:=10;
  Writeln(Round(Camera.Distanse*1000));
  Camera.MoveBy(Shift());
  Graph3D.Camera.MoveOn(-0.2,0.3,-0.1);
  Camera.Rotate(V3D(0,0,2),7);
  var p:=Camera.Position;
  var d:=Camera.LookDirection;
  Writeln(Round(p.X*1000),'|',Round(p.Y*1000),'|',Round(p.Z*1000),'|',calls);
  Writeln(Round(d.X*1000),'|',Round(d.Y*1000),'|',Round(d.Z*1000),'|',Round(Camera.UpDirection.Z));
  Box(P3D(-1.3,0,0),Sz3D(1.2,0.8,1.3),DiffuseMaterial(Colors.CornflowerBlue));
  Sphere(P3D(1.2,0.2,0.1),0.7,DiffuseMaterial(Colors.ForestGreen));
  View3D.Save('graph3d-camera.png');
  Window.Close;
end.

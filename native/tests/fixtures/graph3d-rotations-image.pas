uses Graph3D;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  var cube:=Box(P3D(-1.6,0,-0.25),Sz3D(1.2,0.8,1.3),DiffuseMaterial(Colors.CornflowerBlue));
  cube.Rotate(V3D(1,0,0),25).Rotate(V3D(0,0,1),30);
  var cylinder:=Cylinder(P3D(0,-0.2,-0.6),1.85,0.48,DiffuseMaterial(Colors.Gold));
  cylinder.RotateAt(V3D(0,1,0),55,P3D(0,0,0.92));
  var ellipsoid:=Ellipsoid(P3D(1.35,0.25,0.05),0.45,0.9,0.7,DiffuseMaterial(Colors.ForestGreen));
  ellipsoid.Rotate(V3D(0.5,-1,1),40);
  var p:=cylinder.Position;
  var x:=cube.LocalAxisX;
  Writeln(Round(p.X*1000),'|',Round(p.Z*1000),'|',Round(x.X*1000),'|',Round(x.Y*1000),'|',Round(x.Z*1000));
  View3D.Save('graph3d-rotations.png');
  Window.Close;
end.

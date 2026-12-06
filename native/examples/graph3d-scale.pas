uses Graph3D;

begin
  Window.SetSize(640,480);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  var ellipsoid:=Ellipsoid(P3D(-1.3,0,-0.2),0.45,0.65,0.7,DiffuseMaterial(Colors.ForestGreen));
  ellipsoid.RotateAt(V3D(0,1,0),30,P3D(0,0,0.6)).Scale(1.4);
  var cylinder:=Cylinder(P3D(1.4,0.1,1.3),1.85,0.48,DiffuseMaterial(Colors.Gold));
  cylinder.Scale(-0.9);
  Cube(0,-2,0,1,DiffuseMaterial(Colors.Red)).Scale(0);
end.

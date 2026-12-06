uses Graph3D;

begin
  Window.SetSize(320,240);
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
  var p:=ellipsoid.Position;
  Writeln(Round(p.X*1000),'|',Round(p.Z*1000),'|',Round(ellipsoid.LocalAxisX.Length*1000),
    '|',Round(cylinder.LocalAxisZ.Z*1000));
  View3D.Save('graph3d-scale.png');
  Window.Close;
end.

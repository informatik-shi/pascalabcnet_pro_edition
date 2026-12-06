uses Graph3D;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-5,4);
  Camera.LookDirection:=V3D(-4,5,-4);
  Camera.UpDirection:=V3D(0,0,1);
  var sphere: Graph3D.SphereT:=Sphere(P3D(-0.45,0.2,0),1.1,DiffuseMaterial(Colors.Gold));
  var ellipsoid: Graph3D.EllipsoidT:=Ellipsoid(P3D(0.7,-0.5,0.25),0.7,0.95,0.65,DiffuseMaterial(Colors.ForestGreen));
  Box(P3D(0.3,0.45,-1.15),Sz3D(2.5,1.4,0.25),DiffuseMaterial(Colors.CornflowerBlue));
  View3D.Save('graph3d-spheres.png');
  Window.Close;
end.

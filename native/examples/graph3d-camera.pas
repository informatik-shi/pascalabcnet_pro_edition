uses Graph3D;
begin
  Window.SetSize(640,480);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  Camera.Distanse:=10;
  Camera.MoveBy(V3D(0.2,-0.1,0.2));
  Camera.MoveOn(-0.2,0.3,-0.1);
  Camera.Rotate(V3D(0,0,2),7);
  Box(P3D(-1.3,0,0),Sz3D(1.2,0.8,1.3),DiffuseMaterial(Colors.CornflowerBlue));
  Sphere(P3D(1.2,0.2,0.1),0.7,DiffuseMaterial(Colors.ForestGreen));
end.

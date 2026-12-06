uses Graph3D;

begin
  Window.SetSize(640,480);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  var cube:=Box(P3D(-1.6,0,-0.25),Sz3D(1.2,0.8,1.3),DiffuseMaterial(Colors.CornflowerBlue));
  var alias: Object3D:=cube.Rotate(V3D(0,0,1),90).Scale(1.25);
  alias.MoveToLocal(P3D(0.8,0.4,0.2));
  cube.MoveByLocal(V3D(0.4,-0.8,0));
  cube.Z:=0.3;
  cube.MoveByX(0.2).MoveOnY(-0.2).MoveByZ(-0.1);
  alias.X-=0.5;
  alias.Y:=1.1;
  var sphere:=Sphere(P3D(1.65,0,0),0.65,DiffuseMaterial(Colors.ForestGreen));
  sphere.Rotate(V3D(0,1,0),90).Scale(-0.9);
  sphere.MoveByLocal(0.5,0,0.4);
  sphere.MoveToLocal(0,-0.5,0);
  sphere.MoveOnX(0.1).MoveByY(0.1).MoveOnZ(0.2);
end.

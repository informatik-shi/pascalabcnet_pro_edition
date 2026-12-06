uses Graph3D;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  var a: TriangleT:=Triangle(P3D(-2,0,-0.5),P3D(-0.15,0,-0.5),P3D(-1.1,0,1.25),DiffuseMaterial(Colors.Gold));
  a.P3:=P3D(-1.2,0.2,1.4);
  a.MoveBy(V3D(0.1,0.1,0.1));
  var b:=Graph3D.Triangle(P3D(0,0,0),P3D(1,0,0),P3D(0,1,0),DiffuseMaterial(Colors.CornflowerBlue));
  b.SetPoints(P3D(0.2,0.65,-0.55),P3D(1.3,0.65,1.1),P3D(2.2,0.65,-0.55));
  b.Rotate(V3D(0,0,1),12);
  Sphere(P3D(0.8,0.05,0.05),0.4,DiffuseMaterial(Colors.ForestGreen));
  Writeln(Round(a.P3.X*100),'|',Round(a.P3.Z*100),'|',Round(a.Position.X*100),'|',Round(b.P2.Z*100));
  View3D.Save('graph3d-triangle.png');
  Window.Close;
end.

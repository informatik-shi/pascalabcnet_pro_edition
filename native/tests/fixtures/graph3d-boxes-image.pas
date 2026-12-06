uses Graph3D;
begin
  Graph3D.Window.SetSize(320,240);
  Graph3D.View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-5,4);
  Camera.LookDirection:=V3D(-4,5,-4);
  Camera.UpDirection:=V3D(0,0,1);
  var front: Graph3D.CubeT:=Cube(0.7,-0.6,0.6,1.1,DiffuseMaterial(Colors.ForestGreen));
  var back: Graph3D.BoxT:=Box(-0.2,0.3,-0.2,2.4,1.3,1.7,DiffuseMaterial(Colors.Firebrick));
  Writeln(Camera.Position.X,'|',Camera.LookDirection.Y,'|',Camera.UpDirection.Z,'|',View3D.BackgroundColor.R);
  Graph3D.View3D.Save('graph3d-boxes.png');
  Graph3D.Window.Close;
end.

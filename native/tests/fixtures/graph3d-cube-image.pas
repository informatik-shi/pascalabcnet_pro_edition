uses Graph3D;
begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-5,4);
  Camera.LookDirection:=V3D(-4,5,-4);
  Camera.UpDirection:=V3D(0,0,1);
  Cube(0,0,0,2,DiffuseMaterial(Colors.CornflowerBlue));
  View3D.Save('graph3d-cube.png');
  Window.Close;
end.

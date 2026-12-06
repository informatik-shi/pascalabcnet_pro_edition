uses Graph3D;

begin
  Window.SetSize(640,480);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-5,4);
  Camera.LookDirection:=V3D(-4,5,-4);
  Camera.UpDirection:=V3D(0,0,1);
  var sphere:=Sphere(0,0,0,0.8,DiffuseMaterial(Colors.Gold));
  var subject: Object3D:=sphere;
  subject.MoveTo(P3D(-0.75,0.25,0)).MoveBy(V3D(0.25,-0.5,0.5));
  var box:=Box(P3D(0.25,0.5,-1.25),Sz3D(2,2,2),DiffuseMaterial(Colors.Red));
  box.Visible:=False;
  View3D.Save('graph3d-hidden.png');
  box.Visible:=True;
end.

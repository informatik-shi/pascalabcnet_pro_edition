uses Graph3D;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-5,4);
  Camera.LookDirection:=V3D(-4,5,-4);
  Camera.UpDirection:=V3D(0,0,1);
  var sphere:=Sphere(0,0,0,0.8,DiffuseMaterial(Colors.Gold));
  var alias: Graph3D.Object3D:=sphere;
  alias.MoveTo(P3D(-0.75,0.25,0));
  alias.MoveBy(V3D(0.25,-0.5,0.5)).MoveOn(0,0.25,0.5);
  var pos:=sphere.Position;
  Writeln(pos.X,'|',pos.Y,'|',pos.Z,'|',sphere.Visible);
  var box: Graph3D.ObjectWithMaterial3D:=Box(0,0,0,2,2,2,DiffuseMaterial(Colors.Red));
  box.Visible:=False;
  sphere.Position:=P3D(0,0,0);
  pos:=alias.Position;
  Writeln(pos.X,'|',pos.Y,'|',pos.Z,'|',box.Visible);
  View3D.Save('graph3d-object-hidden.png');
  box.Visible:=True;
  box.MoveTo(0.25,0.5,-1.25);
  View3D.Save('graph3d-object-shown.png');
  Window.Close;
end.

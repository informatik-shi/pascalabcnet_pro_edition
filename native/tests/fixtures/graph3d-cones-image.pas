uses Graph3D;

begin
  Window.SetSize(320,240);
  View3D.HideAll;
  View3D.BackgroundColor:=Colors.White;
  Camera.Position:=P3D(4,-8,6);
  Camera.LookDirection:=V3D(-4,8,-5.7);
  Camera.UpDirection:=V3D(0,0,1);
  var cylinder: CylinderT:=Cylinder(P3D(-1.55,0,-0.8),2.1,0.65,False,DiffuseMaterial(Colors.Gold));
  var cone: TruncatedConeT:=Cone(0,-0.35,-0.8,2.1,0.65,DiffuseMaterial(Colors.ForestGreen));
  var truncated: TruncatedConeT:=TruncatedCone(P3D(1.55,0.2,-0.8),1.85,0.75,0.36,DiffuseMaterial(Colors.CornflowerBlue));
  Writeln(cylinder.Height,'|',cylinder.Radius,'|',cylinder.Topcap,'|',cone.TopRadius,'|',truncated.TopRadius);
  View3D.Save('graph3d-cones.png');
  Window.Close;
end.

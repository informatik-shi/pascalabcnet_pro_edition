uses GraphWPF;
begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Font.Name:='Arial';
  Font.Size:=20;
  Font.Color:=Colors.ForestGreen;
  DrawText(Rect(28,18,120,54),'Площадь',Alignment.Center);
  var right: GraphWPF.GRect:=new GRect(151,65,136,54);
  Font.Color:=Colors.Crimson;
  DrawText(right,42,Alignment.RightBottom);
end.

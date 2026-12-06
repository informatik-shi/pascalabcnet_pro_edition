uses GraphWPF;
begin
  Window.SetSize(130,60);
  Window.Clear(Colors.Gold);
  FillRectangle(10,8,20,14,Colors.ForestGreen);
  Window.Save('узор.png');

  Window.SetSize(420,240);
  Window.Clear(Colors.AliceBlue);
  DrawImage(12,86,'узор.png');
  GraphWPF.DrawImage(160,15,160,80,'узор.png');
  DrawImageUnscaled(240,136,'узор.png');
  Window.Load('узор.png');
  Window.Save('graph-wpf-image-load.png');
  Window.Close;
end.

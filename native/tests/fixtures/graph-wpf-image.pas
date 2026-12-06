uses GraphWPF;
begin
  Window.SetSize(240,160);
  Window.Caption := 'ABC Native';
  Window.Clear(Colors.White);
  Line(10,12,100,12,Colors.Blue);
  FillRectangle(20,25,60,35,RGB(34,139,34));
  DrawRectangle(120,25,80,40,Colors.Black);
  FillCircle(60,110,24,Colors.Red);
  DrawCircle(170,110,24,Colors.Black);
  Window.Save('graph-wpf.png');
  Window.Close;
end.

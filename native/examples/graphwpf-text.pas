uses GraphWPF;
begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Font.Name:='Arial';
  Font.Size:=24;
  Font.Style:=FontStyle.Bold;
  Font.Color:=Colors.ForestGreen;
  TextOut(23,18,'Привет, Qt!');
  Font.Style:=FontStyle.Normal;
  Font.Size:=20;
  TextOut(Pnt(35,71),'Программа',Colors.CornflowerBlue);
  TextOut(45,115,42,Colors.Crimson);
  TextOut(285,177,'Право',Colors.Purple,Alignment.RightBottom);
  TextOut(Pnt(229,104),'Угол',Colors.DarkOrange,Alignment.Center,-25);
end.

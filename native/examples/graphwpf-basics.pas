uses GraphWPF;

begin
  Window.SetSize(400,270);
  Window.Caption := 'GraphWPF в ABC Native';
  Window.Clear(Colors.White);
  Line(30,215,370,215,Colors.SlateGray);
  FillRectangle(55,145,60,70,Colors.SteelBlue);
  FillRectangle(145,115,60,100,Colors.SeaGreen);
  FillRectangle(235,65,60,150,Colors.Coral);
  FillCircle(335,75,25,Colors.Goldenrod);
end.

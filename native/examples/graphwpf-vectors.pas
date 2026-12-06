uses GraphWPF;
begin
  Window.SetSize(540,320);
  Window.Title:='Векторы GraphWPF';
  Window.Clear;
  var origin:=Pnt(90,240);
  var first:=Vect(140,-100);
  var second:=Vect(110,40);
  var corner:=origin+first;
  var finish:=corner+second;
  Pen.Width:=3;
  Arrow(origin,corner,Colors.RoyalBlue);
  Arrow(corner,finish,Colors.DarkOrange);
  Arrow(origin,finish,Colors.ForestGreen);
  Font.Size:=18;
  TextOut(30,25,'Сумма двух векторов');
  TextOut(30,55,'Длины: '+first.Length.ToString+' и '+second.Length.ToString);
  var normal:=first.Ortog.Norm*45;
  Arrow(corner,corner+normal,Colors.Crimson);
end.

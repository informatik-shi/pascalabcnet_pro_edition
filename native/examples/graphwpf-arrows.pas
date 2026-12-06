uses GraphWPF;

begin
  Window.SetSize(420, 230);
  Pen.Width := 2;
  Arrow(40, 185, 380, 185, Colors.DimGray);
  Arrow(Pnt(40, 185), Pnt(40, 30), Colors.DimGray);

  Parameters.ArrowSizeAlong := 16;
  Parameters.ArrowSizeAcross := 7;
  Arrow(Pnt(40, 185), Pnt(290, 75), Colors.Crimson);
  TextOut(280, 50, 'Вектор', Colors.Crimson);
  Window.Save('graphwpf-arrows.png');
end.

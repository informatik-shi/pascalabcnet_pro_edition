uses GraphWPF;

begin
  Window.SetSize(640, 400);
  Pen.Width := 2;
  SetMathematicCoords(-8, 8);
  Pen.Color := Colors.Crimson;
  MoveTo(-8, sin(-8));
  for var i := -159 to 160 do
  begin
    var x := i / 20;
    LineTo(x, sin(x));
  end;
  TextOut(4, 2, 'y = sin(x)', Colors.Crimson);
  Window.Save('graphwpf-coordinates.png');
end.

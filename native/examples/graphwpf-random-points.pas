uses GraphWPF;

begin
  Window.SetSize(420, 260);
  Window.Clear(GrayColor(245));
  Randomize(1234);
  foreach var p in RandomPoints(50, 20) do
    FillCircle(p, 5, RandomColor);
  Window.Save('graphwpf-random-points.png');
end.

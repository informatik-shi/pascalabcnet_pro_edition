uses GraphABC;

begin
  ClearWindow(clWhite);
  SetBrushColor(clYellow);
  SetPenColor(clBlue);
  SetPenWidth(2);
  Rectangle(20,20,120,70);
  Ellipse(140,20,240,70);
  Circle(290,45,25);
  SaveWindow('combined-shapes.png');
  CloseWindow;
end.

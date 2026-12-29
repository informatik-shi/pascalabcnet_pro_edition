uses GraphABC;

begin
  ClearWindow(clWhite);
  SetBrushColor(clGreen);
  FillRectangle(20,20,120,70);
  SetBrushColor(clRed);
  FillCircle(180,45,25);
  SaveWindow('brush-fills.png');
  CloseWindow;
end.

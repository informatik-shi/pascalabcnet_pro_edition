uses GraphABC;
begin
  ClearWindow(clWhite);
  SetPenColor(clBlue);
  DrawRectangle(40,40,240,160);
  FloodFill(100,100,clRed);
  SaveWindow('flood-fill.png');
  CloseWindow;
end.

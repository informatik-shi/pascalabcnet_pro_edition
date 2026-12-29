uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clBlue);
  MoveTo(100,50);
  DrawRectangle(10,10,30,30);
  FloodFill(20,20,clRed);
  FloodFill(20,20,clRed);
  FloodFill(0,0,clGreen);
  SaveWindow('graphabc-flood-fill.png');
  Writeln(GetPixel(20,20).ToString,'|',GetPixel(10,20).ToString,'|',GetPixel(0,0).ToString);
  Writeln(PenX,'|',PenY,'|',PenColor.ToString);
  CloseWindow;
end.

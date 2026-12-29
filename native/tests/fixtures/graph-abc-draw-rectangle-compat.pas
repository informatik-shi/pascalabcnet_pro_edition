uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clRed);
  SetPenWidth(1);
  MoveTo(100,100);
  DrawRectangle(10,10,20,20);
  DrawRectangle(40,40,30,30);
  SaveWindow('graphabc-draw-rectangle.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth);
  CloseWindow;
end.

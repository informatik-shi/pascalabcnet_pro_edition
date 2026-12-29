uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clRed);
  SetPenWidth(1);
  MoveTo(100,100);
  DrawEllipse(10,10,31,31);
  DrawCircle(60,20,10);
  DrawEllipse(110,31,89,10);
  SaveWindow('graphabc-draw-ellipses.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth);
  CloseWindow;
end.

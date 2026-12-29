uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetBrushColor(clRed);
  SetPenColor(clBlue);
  SetPenWidth(1);
  MoveTo(100,200);
  Rectangle(10,10,31,31);
  Ellipse(50,10,71,31);
  Circle(100,20,10);
  SaveWindow('graphabc-combined-shapes.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);
  CloseWindow;
end.

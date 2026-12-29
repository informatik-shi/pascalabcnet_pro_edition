uses GraphABC;
begin
  ClearWindow(clBlue);
  SetSmoothingOff;
  FillRectangle(5,5,15,15);
  SetBrushColor(clRed);
  FillRectangle(30,10,40,20);
  FillRect(50,10,60,20);
  SetBrushColor(clGreen);
  FillEllipse(70,10,91,31);
  FillCircle(110,20,10);
  SaveWindow('graphabc-brush-fills.png');
  Writeln(BrushColor.ToString,'|',PenColor.ToString,'|',PenX,'|',PenY);
  CloseWindow;
end.

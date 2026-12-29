uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetBrushColor(clRed);
  SetPenColor(clBlue);
  SetPenWidth(1);
  MoveTo(200,100);
  DrawRoundRect(10,10,50,40,16,16);
  FillRoundRect(70,10,110,40,16,16);
  RoundRect(130,10,170,40,16,16);
  SaveWindow('graphabc-rounded-rects.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);
  CloseWindow;
end.

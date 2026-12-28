uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clRed);
  SetPenWidth(3);
  MoveTo(10,10);
  LineTo(20,10);
  LineRel(0,10,clBlue);
  SaveWindow('graphabc-lines.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth,'|',SmoothingIsOn);
  CloseWindow;
end.

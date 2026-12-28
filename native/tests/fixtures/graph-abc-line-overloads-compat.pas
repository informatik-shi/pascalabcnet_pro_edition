uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenColor(clRed);
  SetPenWidth(3);
  MoveTo(100,100);
  Line(10,10,20,10);
  Line(10,20,20,20,clBlue);
  Line(Pnt(10,30),Pnt(20,30));
  Line(Pnt(10,40),Pnt(20,40),clGreen);
  SaveWindow('graphabc-line-overloads.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',PenWidth);
  CloseWindow;
end.

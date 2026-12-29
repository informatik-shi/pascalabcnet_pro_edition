uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetBrushColor(clRed);
  SetPenColor(clBlue);
  SetPenWidth(1);
  MoveTo(200,100);
  Arc(20,20,10,0,90);
  FillPie(60,20,10,0,90);
  DrawPie(100,20,10,0,90);
  Pie(140,20,10,0,90);
  SaveWindow('graphabc-angular-shapes.png');
  Writeln(PenX,'|',PenY,'|',PenColor.ToString,'|',BrushColor.ToString);
  CloseWindow;
end.

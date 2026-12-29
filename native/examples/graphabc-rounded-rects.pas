uses GraphABC;

begin
  ClearWindow(clWhite);
  SetBrushColor(clYellow);
  SetPenColor(clBlue);
  SetPenWidth(2);
  DrawRoundRect(20,20,120,80,24,24);
  FillRoundRect(140,20,240,80,24,24);
  RoundRect(260,20,360,80,24,24);
  SaveWindow('rounded-rects.png');
  CloseWindow;
end.

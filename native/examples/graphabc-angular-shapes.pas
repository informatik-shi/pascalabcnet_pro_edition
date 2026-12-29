uses GraphABC;

begin
  ClearWindow(clWhite);
  SetBrushColor(clYellow);
  SetPenColor(clBlue);
  SetPenWidth(2);
  Arc(50,60,35,0,120);
  FillPie(140,60,35,0,120);
  DrawPie(230,60,35,0,120);
  Pie(320,60,35,0,120);
  SaveWindow('angular-shapes.png');
  CloseWindow;
end.

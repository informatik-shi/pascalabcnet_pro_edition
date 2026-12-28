uses GraphABC;

begin
  ClearWindow(clWhite);
  SetPenColor(clRoyalBlue);
  SetPenWidth(4);
  MoveTo(40,40);
  LineTo(240,40);
  LineRel(0,120);
  LineRel(-200,0,clOrange);
  LineTo(40,40,clOrange);
end.

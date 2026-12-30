uses GraphABC;

begin
  SetWindowTitle('GraphABC | Polygon & Curve');
  ClearWindow(RGB(238,246,255));
  SetPenColor(RGB(34,68,104));
  SetPenWidth(3);

  // The same points can form a broken line or a smooth curve.
  var ridge := Arr(Pnt(0,245), Pnt(135,91), Pnt(248,215),
                   Pnt(362,125), Pnt(533,235), Pnt(639,160));
  SetBrushColor(RGB(133,187,190));
  FillPolygon((0,245),(135,91),(248,215),(362,125),(533,235),
              (639,160),(639,480),(0,480));
  Polyline(ridge);
  SetPenColor(RGB(230,107,63));
  Curve(ridge);

  SetPenColor(RGB(34,68,104));
  SetBrushColor(RGB(252,202,99));
  Polygon((235,320),(433,320),(387,370),(270,370));
  SetBrushColor(clWhite);
  Polygon((328,197),(328,308),(254,308));
  DrawPolygon((342,224),(396,308),(342,308));
  SetBrushColor(RGB(100,166,221));
  ClosedCurve((198,398),(319,386),(466,396),(339,415));
  DrawClosedCurve((48,314),(94,286),(141,313),(94,342));
  SetBrushColor(clWhite);
  FillClosedCurve((410,72),(445,52),(490,58),(524,80),(483,91),(433,90));
end.

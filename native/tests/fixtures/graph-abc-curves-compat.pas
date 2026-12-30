uses GraphABC;
begin
  ClearWindow(clWhite);
  SetSmoothingOff;
  SetPenWidth(3);
  SetPenColor(clBlue);
  SetBrushColor(clRed);
  Curve((20,50),(50,20),(80,50),(110,20));
  var outline := Arr(Pnt(140,20), Pnt(180,20), Pnt(180,60), Pnt(140,60));
  DrawClosedCurve(outline);
  FillClosedCurve((210,20),(250,20),(250,60),(210,60));
  var corners := Arr((280,20),(320,20),(320,60),(280,60));
  GraphABC.ClosedCurve(corners);
  Curve(Arr(Pnt(20,90),Pnt(110,90)));
  SaveWindow('graphabc-curves.png');
  Writeln(PenX,'|',PenY,'|',PenWidth,'|',SmoothingIsOn);
  CloseWindow;
end.

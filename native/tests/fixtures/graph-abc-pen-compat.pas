uses GraphABC;
begin
  Writeln(PenColor.ToString,'|',PenWidth,'|',PenX,'|',PenY,'|',SmoothingIsOn);
  SetPenColor(clFuchsia);Writeln(PenColor.ToString,'|',PenColor.IsNamedColor,'|',PenColor=clMagenta);
  SetPenColor(ARGB(1,2,3,4));Writeln(PenColor.ToString,'|',PenColor.IsNamedColor);
  SetPenWidth(16777217);Writeln(PenWidth);SetPenWidth(-3);Writeln(PenWidth);SetPenWidth(0);Writeln(PenWidth);
  MoveTo(integer.MaxValue,integer.MinValue);MoveRel(1,-1);Writeln(PenX,'|',PenY);
  SetSmoothingOff;Writeln(SmoothingIsOn);SetSmoothing(true);Writeln(SmoothingIsOn);
end.

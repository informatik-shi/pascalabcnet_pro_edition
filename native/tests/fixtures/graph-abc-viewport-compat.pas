uses GraphABC;

begin
  ClearWindow(clWhite);
  SetPixel(411,223,clBlue);
  var resize: procedure(w,h: integer) := GraphABC.SetWindowSize;
  resize(321,201);
  ClearWindow(clRed);
  SetPixel(0,0,clYellow);
  var center: Point := WindowCenter;
  Writeln(WindowWidth,'|',WindowHeight,'|',center.X,'|',center.Y);
  Writeln(GraphBoxLeft,'|',GraphBoxTop,'|',GraphBoxWidth,'|',GraphBoxHeight);
  SaveWindow('tile.png');
  SaveWindow('pattern.png');
  SetWindowWidth(540);
  SetWindowHeight(376);
  Writeln(WindowWidth,'|',WindowHeight,'|',center.X,'|',center.Y);
  Writeln(GetPixel(411,223).ToArgb,'|',GetPixel(321,201).ToArgb);
  SetBrushColor(clLime);
  FillWindow('pattern.png');
  Writeln(GetPixel(321,201).ToArgb,'|',GetPixel(411,223).ToArgb,'|',BrushColor.ToString);
  ClearWindow(clBlue);
  LoadWindow('tile.png');
  Writeln(WindowWidth,'|',WindowHeight,'|',GetPixel(0,0).ToArgb,'|',GetPixel(411,223).ToArgb);
  SetWindowSize(272,165);
  ClearWindow(clLime);
  SetPixel(11,12,clBlack);
  SaveWindow('tile.png');
  ClearWindow(clWhite);
  GraphABC.LoadWindow('tile.png');
  Writeln(WindowWidth,'|',WindowHeight,'|',GetPixel(11,12).ToArgb);
  SetWindowSize(573,359);
  GraphABC.FillWindow('tile.png');
  Writeln(WindowWidth,'|',WindowHeight,'|',BrushColor.ToString);
  Sleep(100);
  SaveWindow('graphabc-viewport.png');
  CloseWindow;
end.

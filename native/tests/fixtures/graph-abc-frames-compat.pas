uses GraphABC;

begin
  Window.SetSize(320,210);
  CenterWindow;
  Window.Title := 'Frames';
  SetSmoothingOff;
  Window.Clear(clWhite);
  LockDrawing;
  Brush.Color := clBlue;
  FillRectangle(20,30,120,110);
  Writeln('blue=',GetPixel(40,50).ToArgb);
  Window.Save('locked.png');
  var refresh: procedure := GraphABC.Redraw;
  refresh();
  Sleep(30);
  GraphABC.LockDrawing;
  Brush.Color := clRed;
  FillRectangle(70,80,170,160);
  FullRedraw;
  Writeln('red=',GetPixel(100,90).ToArgb);
  GraphABC.Window.CenterOnScreen;
  GraphABC.UnlockDrawing;
  PutPixel(200,150,clGreen);
  Sleep(30);
  Writeln(Window.Title,'|',WindowWidth,'|',WindowHeight);
  Window.Save('graphabc-frames.png');
  Window.Close;
end.

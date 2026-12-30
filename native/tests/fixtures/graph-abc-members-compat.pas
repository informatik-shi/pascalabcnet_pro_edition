uses GraphABC;

begin
  var resize: procedure(w,h: integer) := Window.SetSize;
  resize(321,201);
  Window.Title := 'Moon';
  Writeln(Window.Caption,'|',WindowWidth,'|',Window.Height,'|',Window.Center.X);
  GraphABC.Window.Caption := 'Star';
  Window.Width := 411;
  GraphABC.Window.Height := 251;
  var p := GraphABC.Window.Center;
  Writeln(WindowTitle,'|',GraphABC.Window.Width,'|',WindowHeight,'|',p.X,'|',p.Y);
  Window.Clear;
  SetSmoothingOff;
  Pen.Width := 1;
  Pen.Color := clBlue;
  GraphABC.Brush.Color := clRed;
  MoveTo(14,15);
  LineTo(28,15);
  FillRectangle(30,40,69,79);
  Writeln(Pen.X,'|',GraphABC.Pen.Y,'|',Pen.Width,'|',Pen.Color.ToString,'|',Brush.Color.ToString);
  Sleep(100);
  Window.Save('small.png');
  GraphABC.Window.Clear(clYellow);
  Window.Load('small.png');
  Window.SetSize(540,372);
  Window.Fill('small.png');
  Writeln(Window.Width,'|',Window.Height,'|',GetPixel(450,305).ToArgb,'|',BrushColor.ToString);
  Sleep(100);
  GraphABC.Window.Save('graphabc-members.png');
  Window.Close;
end.

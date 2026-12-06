uses GraphWPF, TurtleWPF;
begin
  Window.SetSize(240,160);
  TurtleWPF.Hide;
  Writeln(Pen.X,'|',Pen.Y);
  TurtleWPF.MoveTo(40,70);
  TurtleWPF.SetWidth(5);
  TurtleWPF.SetColor(TurtleWPF.Colors.Blue);
  TurtleWPF.Down;
  TurtleWPF.Forw(30);
  TurtleWPF.TurnRight(90);
  TurtleWPF.Forw(65);
  TurtleWPF.Turn(90);
  TurtleWPF.Forw(45);
  TurtleWPF.TurnLeft(90);
  TurtleWPF.Back(20);
  TurtleWPF.Up;
  TurtleWPF.Forw(90);
  Writeln(Round(Pen.X),'|',Round(Pen.Y),'|',Pen.Width);
  Randomize(1234);
  var sample:=TurtleWPF.RandomColor;
  Writeln(sample.R,'|',sample.G,'|',sample.B);
  TurtleWPF.Save('turtle-hidden.png');
  TurtleWPF.Show;
  TurtleWPF.Save('turtle-visible.png');
  Window.Close;
end.

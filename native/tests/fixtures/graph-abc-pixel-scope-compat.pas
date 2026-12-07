uses GraphABC,GraphWPF;
begin
  GraphWPF.Window.SetSize(80,60);GraphWPF.Window.Clear(GraphWPF.Colors.Blue);
  GraphABC.ClearWindow(GraphABC.clWhite);SetPixel(1,1,GraphABC.clRed);
  Writeln(GraphABC.GetPixel(1,1),'|',GraphABC.WindowWidth,'|',GraphABC.WindowHeight);
  SetPixel(10,10,GraphWPF.Colors.Lime);
  var abcWriter: procedure(x,y: integer;c: GraphABC.Color) := SetPixel;
  var wpfWriter: procedure(x,y: real;c: GraphWPF.Color) := SetPixel;
  abcWriter(1,1,GraphABC.clRed);wpfWriter(10,10,GraphWPF.Colors.Lime);
  var inferredWriter := SetPixel;inferredWriter(10,10,GraphWPF.Colors.Lime);
  GraphWPF.Window.Save('graphabc-mixed-wpf.png');
  GraphABC.SaveWindow('graphabc-mixed-abc.png');
  Writeln(GraphABC.GetPixel(10,10),'|',GraphABC.GetPixel(1,1));
  GraphABC.CloseWindow;
end.

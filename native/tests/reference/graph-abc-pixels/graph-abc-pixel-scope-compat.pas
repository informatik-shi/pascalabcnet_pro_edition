uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pixel-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  GraphWPF.Window.SetSize(80,60);GraphWPF.Window.Clear(GraphWPF.Colors.Blue);
  GraphABC.ClearWindow(GraphABC.clWhite);SetPixel(1,1,GraphABC.clRed);
  OracleRow(GraphABC.GetPixel(1,1),'|',GraphABC.WindowWidth,'|',GraphABC.WindowHeight);
  SetPixel(10,10,GraphWPF.Colors.Lime);
  var abcWriter: procedure(x,y: integer;c: GraphABC.Color) := SetPixel;
  var wpfWriter: procedure(x,y: real;c: GraphWPF.Color) := SetPixel;
  abcWriter(1,1,GraphABC.clRed);wpfWriter(10,10,GraphWPF.Colors.Lime);
  var inferredWriter := SetPixel;inferredWriter(10,10,GraphWPF.Colors.Lime);
  GraphWPF.Window.Save('graphabc-mixed-wpf.png');
  GraphABC.SaveWindow('graphabc-mixed-abc.png');
  OracleRow(GraphABC.GetPixel(10,10),'|',GraphABC.GetPixel(1,1));
  GraphABC.CloseWindow;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

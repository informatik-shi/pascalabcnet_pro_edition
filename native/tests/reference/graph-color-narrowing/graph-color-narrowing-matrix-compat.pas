uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-color-narrowing-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var a:=i*31-257;var r:=i*67-1025;var g:=i*127+256;var b:=i*193-4097;
    var drawing:=GraphABC.ARGB(a,r,g,b);var media:=GraphWPF.ARGB(a,r,g,b);
    OracleRow(drawing.ToArgb,'|',drawing.Name,'|',media);
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

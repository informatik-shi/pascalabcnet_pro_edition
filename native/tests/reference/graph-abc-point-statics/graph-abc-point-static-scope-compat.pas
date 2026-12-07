uses GraphWPF,GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-static-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Pixel=Point;
const origin=Point.Empty;standard=default(Pixel);
begin
  OracleRow(Point.Empty.ToString,'|',GraphABC.Point.Empty.ToString,'|',origin=standard);
  var p:=Pixel.Empty;p.Offset(1,2);OracleRow(origin.ToString,'|',p.ToString);
  var Point:=17;OracleRow(Point,'|',GraphABC.Point.Empty.ToString);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

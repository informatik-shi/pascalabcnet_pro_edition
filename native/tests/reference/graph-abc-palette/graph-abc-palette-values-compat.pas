uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-palette-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

const red=clRed;blue:GraphABC.Color=GraphABC.clBlue;another=red;
type WidthRange=0..defaultWindowWidth;
begin
  OracleRow(red,'|',blue,'|',another,'|',red=another);
  OracleRow(clFuchsia=clMagenta,'|',clFuchsia.ToArgb=clMagenta.ToArgb,'|',clRed=RGB(255,0,0));
  OracleRow(clTransparent,'|',clTransparent.A,'|',clTransparent.Name,'|',clTransparent.IsKnownColor);
  var empty:Color;OracleRow(empty,'|',empty=clTransparent);
  var index:WidthRange:=640;OracleRow(defaultWindowWidth,'|',GraphABC.defaultWindowHeight,'|',index);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var c:=RGB(1,2,3);
  OracleRow(c,'|',c.ToString,'|',c.Name,'|',c.ToArgb);
  OracleRow(c.A,'|',c.R,'|',c.G,'|',c.B,'|',GetAlpha(c),'|',GetRed(c),'|',GetGreen(c),'|',GetBlue(c));
  OracleRow(c.IsEmpty,'|',c.IsKnownColor,'|',c.IsNamedColor,'|',c.IsSystemColor);
  c:=ARGB(4,5,6,7);OracleRow(c,'|',c.Name,'|',c.ToArgb);
  OracleRow(RedColor(12),'|',GreenColor(13),'|',BlueColor(14));
  var empty:Color;OracleRow(empty,'|',empty.Name,'|',empty.IsEmpty,'|',empty.ToArgb);
  OracleRow(empty=ARGB(0,0,0,0));
  var factory:(byte,byte,byte)->Color:=RGB;c:=factory(8,9,10);OracleRow(c);
  Randomize(123);c:=clRandom;OracleRow(c,'|',Random(255));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

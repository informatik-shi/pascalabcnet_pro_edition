uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var a:=byte(i*31 mod 256);var r:=byte(i*67 mod 256);
    var g:=byte(i*127 mod 256);var b:=byte(i*193 mod 256);
    var c:=ARGB(a,r,g,b);var opaque:=RGB(r,g,b);
    OracleRow(c.ToArgb,'|',c.Name,'|',GetAlpha(c),'|',GetRed(c),'|',GetGreen(c),'|',GetBlue(c),'|',opaque=ARGB(255,r,g,b));
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

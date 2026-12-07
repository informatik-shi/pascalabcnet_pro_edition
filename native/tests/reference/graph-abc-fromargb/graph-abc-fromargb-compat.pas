uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-fromargb-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
begin
  OracleRow(Color.FromArgb(-16711165),'|',Color.FromArgb(1,2,3),'|',Color.FromArgb(4,5,6,7));
  OracleRow(Paint.FromArgb(128,clRed),'|',GraphABC.Color.FromArgb(255,clRed).Equals(clRed));
  OracleRow(Color.FromArgb(0),'|',Color.FromArgb(integer.MinValue),'|',Color.FromArgb(integer.MaxValue));
  var empty:Color;OracleRow(Color.FromArgb(0).Equals(empty),'|',Color.FromArgb(255,empty).Equals(RGB(0,0,0)));
  var n:int64:=int64.MaxValue;OracleRow(Color.FromArgb(n),'|',Color.FromArgb(byte(1),word(2),shortint(3)));
  OracleRow(Color.FromArgb(255,clTransparent),'|',Color.FromArgb(0,clBlue));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

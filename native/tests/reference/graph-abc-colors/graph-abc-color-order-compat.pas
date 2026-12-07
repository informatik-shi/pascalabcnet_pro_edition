uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-order-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Drawing=GraphABC.Color;Media=GraphWPF.Color;
begin
  var a:Drawing:=GraphABC.RGB(1,2,3);var b:Media:=GraphWPF.RGB(1,2,3);
  OracleRow(a,'|',b);
  var selected:Color:=GraphWPF.RGB(4,5,6);OracleRow(selected);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

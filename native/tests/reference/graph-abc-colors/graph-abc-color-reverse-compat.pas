uses GraphWPF,GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-reverse-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var selected:Color:=GraphABC.RGB(4,5,6);OracleRow(selected);
  var a:GraphWPF.Color:=GraphWPF.RGB(1,2,3);var b:GraphABC.Color:=GraphABC.RGB(1,2,3);
  OracleRow(a,'|',b);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

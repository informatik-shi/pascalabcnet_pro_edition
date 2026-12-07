uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-moneygreen-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

procedure Change(var c:Color);
begin c:=clBlue;end;
begin
  OracleRow(clMoneyGreen);
  var copy:=clMoneyGreen;var boxed:object:=clMoneyGreen;
  clMoneyGreen:=clRed;OracleRow(GraphABC.clMoneyGreen);
  Change(GraphABC.clMoneyGreen);OracleRow(clMoneyGreen);
  OracleRow(copy);OracleRow(boxed);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

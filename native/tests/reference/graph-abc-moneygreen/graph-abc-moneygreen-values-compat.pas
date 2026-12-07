uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-moneygreen-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  var get:()->integer:=clMoneyGreen.ToArgb;var text:()->string:=clMoneyGreen.ToString;
  clMoneyGreen:=clRed;OracleRow(get(),'|',text());
  var colors:=Arr(clMoneyGreen,GraphABC.clMoneyGreen);clMoneyGreen:=ARGB(4,5,6,7);
  OracleRow(colors[0],'|',colors[1],'|',clMoneyGreen);
  var channelReader:Color->integer:=GetRed;OracleRow(channelReader(clMoneyGreen));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

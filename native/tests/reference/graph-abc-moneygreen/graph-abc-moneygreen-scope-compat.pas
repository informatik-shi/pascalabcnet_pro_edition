uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-moneygreen-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var startup:=clMoneyGreen;
procedure Paint;
begin clMoneyGreen:=clRed;end;
function ReadColor:Color;
begin Result:=GraphABC.clMoneyGreen;end;
begin
  var reader:()->Color:=ReadColor;var closure:()->Color:=()->clMoneyGreen;
  OracleRow(startup);Paint;OracleRow(reader());OracleRow(closure());
  begin
    var clMoneyGreen:=17;OracleRow(clMoneyGreen);OracleRow(GraphABC.clMoneyGreen);
  end;
  GraphABC.clMoneyGreen:=ARGB(4,5,6,7);OracleRow(reader());OracleRow(closure());
__oracleWriter.Close;GraphABC.CloseWindow;
end.

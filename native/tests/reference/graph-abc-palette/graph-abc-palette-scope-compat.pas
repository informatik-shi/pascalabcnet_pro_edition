uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-palette-scope-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Holder=record clRed:integer end;
function clRed:integer;
begin Result:=23;end;
begin
  OracleRow(clRed,'|',GraphABC.clRed);
  var clBlue:=17;OracleRow(clBlue,'|',GraphABC.clBlue);
  var defaultWindowWidth:=7;OracleRow(defaultWindowWidth,'|',GraphABC.defaultWindowWidth);
  begin
    var GraphABC:Holder;GraphABC.clRed:=31;OracleRow(GraphABC.clRed);
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

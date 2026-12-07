uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-shadow-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Point=record z:integer;end;
function Pnt:string:='user';
begin
  var local:Point;local.z:=17;
  OracleRow(local.z,'|',Pnt(),'|',GraphABC.Pnt(1,2).ToString);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

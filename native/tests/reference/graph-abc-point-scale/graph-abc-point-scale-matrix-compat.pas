uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-scale-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var p:=Pnt(i-256,511-i);var factor:=(i mod 9-4)/2.0;
    var result:=p*factor;
    OracleRow(result.ToString,'|',result.GetHashCode,'|',p.ToString);
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var packed:=i*1048577-268435457;var p:=new Point(packed);
    OracleRow(p.X,'|',p.Y,'|',p.ToString,'|',p.GetHashCode,'|',p.IsEmpty);
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

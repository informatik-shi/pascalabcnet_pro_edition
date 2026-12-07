uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-tuple-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var input:=(i*1048577-268435457,268435457-i*65537);
    var p:Point:=input;var output:(integer,integer):=p;
    OracleRow(p.ToString,'|',output.Item1,'|',output.Item2,'|',input.Equals(output),'|',object(input)=object(output));
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

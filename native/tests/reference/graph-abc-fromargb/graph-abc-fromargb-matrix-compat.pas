uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-fromargb-matrix-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  for var i:=0 to 511 do
  begin
    var a:=i*31 mod 256;var r:=(i*67+i div 256) mod 256;var g:=i*127 mod 256;var b:=i*193 mod 256;
    var c:=Color.FromArgb(a,r,g,b);var bits:=c.ToArgb;
    OracleRow(c,'|',c.Name,'|',c.GetHashCode,'|',Color.FromArgb(bits).Equals(c),'|',Color.FromArgb(a,Color.FromArgb(r,g,b)).Equals(c));
  end;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

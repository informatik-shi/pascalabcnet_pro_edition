uses GraphABC,GraphWPF;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-color-narrowing-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var calls:=0;
function Next:integer;
begin calls+=1;Result:=256+calls;end;
begin
  foreach var value in Arr(-1,0,255,256,257,integer.MinValue,integer.MaxValue) do
    OracleRow(value,'|',GraphABC.RGB(value,value,value),'|',GraphWPF.RGB(value,value,value));
  OracleRow(GraphABC.RGB(-1,256,257),'|',GraphWPF.RGB(-1,256,257));
  OracleRow(GraphABC.ARGB(uint64.MaxValue,int64.MinValue,longword.MaxValue,word.MaxValue),'|',
    GraphWPF.ARGB(uint64.MaxValue,int64.MinValue,longword.MaxValue,word.MaxValue));
  OracleRow(GraphABC.RedColor(-1),'|',GraphABC.GreenColor(256),'|',GraphABC.BlueColor(257));
  OracleRow(GraphABC.RGB(shortint.MinValue,smallint.MinValue,byte.MaxValue));
  var make: function(r,g,b:byte):GraphABC.Color := GraphABC.RGB;
  var value:integer:=257;OracleRow(make(value,value,value));
  OracleRow(GraphABC.RGB(Next(),Next(),Next()),'|',calls);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

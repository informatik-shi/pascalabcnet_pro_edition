uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-equals-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
const red=clRed;
begin
  var c:=clRed;OracleRow(c.Equals(clRed),'|',c.Equals(RGB(255,0,0)),'|',c.Equals(nil),'|',c.Equals(17));
  var empty:Color;OracleRow(empty.Equals(ARGB(0,0,0,0)),'|',empty.Equals(empty),'|',red.Equals(clRed));
  var saved:object->boolean:=c.Equals;var inferred:=c.Equals;c:=clBlue;
  OracleRow(saved(clRed),'|',saved(clBlue),'|',inferred(clRed));
  OracleRow(Color.Equals(clBlue,c),'|',GraphABC.Color.Equals(nil,nil),'|',Paint.Equals(clRed,RGB(255,0,0)));
  var compare:(object,object)->boolean:=Paint.Equals;var standard:(object,object)->boolean:=object.Equals;
  OracleRow(compare(clBlue,c),'|',compare(clRed,c),'|',compare.Equals(standard));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

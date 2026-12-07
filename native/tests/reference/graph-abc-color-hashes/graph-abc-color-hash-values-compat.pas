uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-hash-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

const red=clRed;
var calls:=0;
function Make:Color;
begin calls+=1;Result:=ARGB(4,5,6,7);end;
procedure Show(const c:Color);
begin OracleRow(c.GetHashCode);end;
begin
  var c:=RGB(1,2,3);var saved:()->integer:=c.GetHashCode;c:=clBlue;
  OracleRow(saved(),'|',c.GetHashCode,'|',red.GetHashCode);
  var box:object:=c;c:=clRed;OracleRow(box.GetHashCode,'|',c.GetHashCode);
  var getter:()->integer:=Make().GetHashCode;OracleRow(calls,'|',getter(),'|',calls);
  OracleRow(Make().GetHashCode,'|',calls);Show(clTransparent);
  var colors:=Arr(clFuchsia,clMagenta);OracleRow(colors[0].GetHashCode,'|',colors[1].GetHashCode);
  var empty:Color;OracleRow(empty.GetHashCode);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

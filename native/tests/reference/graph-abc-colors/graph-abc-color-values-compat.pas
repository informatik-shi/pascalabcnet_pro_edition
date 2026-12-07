uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-color-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
begin
  var a:=RGB(1,2,3);var b:=a;a:=ARGB(4,5,6,7);OracleRow(a,'|',b);
  var toArgb:()->integer:=b.ToArgb;b:=RGB(8,9,10);OracleRow(toArgb(),'|',b.ToArgb);
  var rgba:(byte,byte,byte,byte)->Paint:=GraphABC.ARGB;
  var red:Paint->integer:=GraphABC.GetRed;var alpha:Paint->integer:=GraphABC.GetAlpha;
  a:=rgba(11,12,13,14);OracleRow(red(a),'|',alpha(a),'|',a.Name);
  var empty:Paint;var boxed:object:=a;OracleRow(boxed,'|',empty=ARGB(0,0,0,0));
  var random:()->Paint:=GraphABC.clRandom;Randomize(123);OracleRow(random());
  var Color:=17;a:=GraphABC.RGB(3,4,5);OracleRow(Color,'|',a);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

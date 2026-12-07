uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-fromargb-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;PackedFactory=integer->Paint;
begin
  var packed:PackedFactory:=Color.FromArgb;
  var rgb:(integer,integer,integer)->Paint:=Paint.FromArgb;
  var argb:(integer,integer,integer,integer)->Paint:=GraphABC.Color.FromArgb;
  var alpha:(integer,Paint)->Paint:=Color.FromArgb;
  OracleRow(packed(-1),'|',rgb(1,2,3),'|',argb(4,5,6,7),'|',alpha(128,clRed));
  var inferred:=Paint.FromArgb;OracleRow(inferred(1));
  var boxed:object:=packed;var restored:=PackedFactory(boxed);OracleRow(restored(16777215));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

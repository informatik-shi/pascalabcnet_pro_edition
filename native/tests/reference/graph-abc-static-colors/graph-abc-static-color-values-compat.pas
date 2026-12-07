uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-static-color-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Paint=GraphABC.Color;
const pale=Color.AliceBlue;nothing=Color.Empty;
begin
  var empty:Color;OracleRow(nothing,'|',nothing=empty,'|',nothing=ARGB(0,0,0,0));
  var colors:=new Color[1];OracleRow(nothing=default(Color),'|',nothing=colors[0],'|',empty=colors[0],'|',nothing.Equals(colors[0]));
  OracleRow(pale,'|',pale.GetHashCode,'|',pale.Equals(Paint.AliceBlue));
  OracleRow(Paint.Aqua.Equals(clCyan),'|',Paint.Aqua.ToArgb=clCyan.ToArgb);
  var boxed:object:=Paint.AntiqueWhite;OracleRow(boxed,'|',boxed.GetHashCode);
  OracleRow(GraphABC.Color.LightSkyBlue,'|',Paint.Transparent.A,'|',nothing.Name);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

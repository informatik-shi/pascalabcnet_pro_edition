uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pixel-values-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type PixelWriter=procedure(x,y:integer;c:Color);
     PixelReader=function(x,y:integer):Color;
     Cleaner=procedure(c:Color);
     WidthReader=function:integer;
begin
  var put:PixelWriter:=GraphABC.PutPixel;var setp:PixelWriter:=SetPixel;var readp:PixelReader:=GetPixel;
  var clear:Cleaner:=ClearWindow;var width:WidthReader:=WindowWidth;
  OracleRow(put.Equals(setp),'|',width());
  clear(clBlack);put(10,11,clRed);OracleRow(readp(10,11),'|',readp(0,0));
  SaveWindow('graphabc-saved.png');
  GraphABC.CloseWindow;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

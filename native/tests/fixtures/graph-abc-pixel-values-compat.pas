uses GraphABC;
type PixelWriter=procedure(x,y:integer;c:Color);
     PixelReader=function(x,y:integer):Color;
     Cleaner=procedure(c:Color);
     WidthReader=function:integer;
begin
  var put:PixelWriter:=GraphABC.PutPixel;var setp:PixelWriter:=SetPixel;var readp:PixelReader:=GetPixel;
  var clear:Cleaner:=ClearWindow;var width:WidthReader:=WindowWidth;
  Writeln(put.Equals(setp),'|',width());
  clear(clBlack);put(10,11,clRed);Writeln(readp(10,11),'|',readp(0,0));
  SaveWindow('graphabc-saved.png');
  GraphABC.CloseWindow;
end.
uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-pixels-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

begin
  OracleRow(WindowWidth,'|',WindowHeight,'|',WindowCaption);
  OracleRow(GetPixel(0,0));
  SetPixel(1,1,ARGB(128,0,0,255));OracleRow(GetPixel(1,1));
  PutPixel(1,1,ARGB(128,255,0,0));OracleRow(GetPixel(1,1));
  SetPixel(-1,-1,clRed);SetPixel(ScreenWidth,ScreenHeight,clBlue);OracleRow(GetPixel(0,0));
  SetPixel(WindowWidth,0,clRed);
  ClearWindow(ARGB(128,0,255,0));OracleRow(GetPixel(1,1));
  OracleRow(GetPixel(WindowWidth,0));
  SaveWindow('graphabc-pixels.jpg');SaveWindow('graphabc-pixels-image');
  ClearWindow;OracleRow(GetPixel(1,1),'|',GetPixel(WindowWidth,0));
  CloseWindow;
__oracleWriter.Close;GraphABC.CloseWindow;
end.

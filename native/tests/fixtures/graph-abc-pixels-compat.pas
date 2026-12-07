uses GraphABC;
begin
  Writeln(WindowWidth,'|',WindowHeight,'|',WindowCaption);
  Writeln(GetPixel(0,0));
  SetPixel(1,1,ARGB(128,0,0,255));Writeln(GetPixel(1,1));
  PutPixel(1,1,ARGB(128,255,0,0));Writeln(GetPixel(1,1));
  SetPixel(-1,-1,clRed);SetPixel(ScreenWidth,ScreenHeight,clBlue);Writeln(GetPixel(0,0));
  SetPixel(WindowWidth,0,clRed);
  ClearWindow(ARGB(128,0,255,0));Writeln(GetPixel(1,1));
  Writeln(GetPixel(WindowWidth,0));
  SaveWindow('graphabc-pixels.jpg');SaveWindow('graphabc-pixels-image');
  ClearWindow;Writeln(GetPixel(1,1),'|',GetPixel(WindowWidth,0));
  CloseWindow;
end.
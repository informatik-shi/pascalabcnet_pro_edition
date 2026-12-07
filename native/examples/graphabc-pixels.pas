uses GraphABC;

begin
  ClearWindow(clBlack);
  for var y := 0 to WindowHeight-1 do
    for var x := 0 to WindowWidth-1 do
      SetPixel(x,y,RGB(x mod 256,y mod 256,(x+y) mod 256));
  SaveWindow('graphabc-pixels.png');
end.

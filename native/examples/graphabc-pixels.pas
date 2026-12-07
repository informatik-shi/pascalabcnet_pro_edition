uses GraphABC;

begin
  ClearWindow(clBlack);
  for var y := 0 to 95 do
    for var x := 0 to 127 do
      SetPixel(x+256,y+192,RGB(byte(x*2),byte(y*2),byte((x+y) mod 256)));
  SaveWindow('graphabc-pixels.png');
end.

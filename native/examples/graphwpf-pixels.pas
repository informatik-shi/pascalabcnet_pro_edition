uses GraphWPF;

begin
  Window.SetSize(256,145);
  Window.Clear(Colors.AliceBlue);

  var colors:=new GColor[72,64];
  for var x:=0 to 71 do
    for var y:=0 to 63 do
      colors[x,y]:=RGB(byte(x*255 div 71),byte(y*255 div 63),190);

  DrawPixels(28,45,colors);
  SetPixels(228,45,72,64,(x,y) ->
    ARGB(byte(x*255 div 71),100,byte(y*255 div 63),230));

  TextOut(28,20,'Массив цветов');
  TextOut(228,20,'Функция цвета');
  Window.Save('graphwpf-pixels.png');
end.

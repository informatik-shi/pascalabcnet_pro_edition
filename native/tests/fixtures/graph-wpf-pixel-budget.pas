uses GraphWPF;

begin
  Window.SetSize(420,215);
  Window.Clear(Colors.AliceBlue);

  var colors:=new GColor[150,112];
  for var x:=0 to 149 do
    for var y:=0 to 111 do
      colors[x,y]:=RGB(byte(x*255 div 149),byte(y*255 div 111),190);

  DrawPixels(35,46,colors);
  SetPixels(235,46,150,112,(x,y) ->
    ARGB(byte(x*255 div 149),100,byte(y*255 div 111),230));

  TextOut(35,20,'Массив цветов');
  TextOut(235,20,'Функция цвета');
  Window.Save('graphwpf-large-pixels.png');
  Window.Close;
end.

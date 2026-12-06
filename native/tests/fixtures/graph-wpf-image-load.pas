uses GraphWPF;

var Calls:=0;
function ImageName: string;
begin
  Calls+=1;
  Result:='узор.png';
end;

begin
  Window.SetSize(130,60);
  Window.Clear(Colors.Gold);
  FillRectangle(10,8,20,14,Colors.ForestGreen);
  Window.Save('узор.png');
  var (w,h):=GraphWPF.ImageSize(ImageName);
  Writeln(w,'|',h,'|',Calls,'|',ImageWidth('узор.png'),'|',GraphWPF.ImageHeight('узор.png'));
  Window.Save('размер.png');
  Writeln(ImageSize('размер.png').Item1);

  Window.SetSize(420,240);
  Window.Clear(Colors.AliceBlue);
  DrawImage(12,86,'узор.png');
  GraphWPF.DrawImage(160,15,160,80,'узор.png');
  DrawImageUnscaled(240,136,'узор.png');
  Window.Load('узор.png');
  Window.Save('graph-wpf-image-load.png');
  Window.Save('размер.png');
  var resized:=ImageSize('размер.png');
  Writeln(resized.Item1,'|',resized.Item2);
  Window.Close;
end.

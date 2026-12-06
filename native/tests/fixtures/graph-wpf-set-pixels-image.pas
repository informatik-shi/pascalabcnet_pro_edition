uses GraphWPF;

var Order: string;
function CellColor(x,y:integer): GColor;
begin
  Order+=x.ToString+y.ToString+'|';
  if x=0 then
    Result:=y=0 ? Colors.Crimson : Colors.DarkOrange
  else
    Result:=y=0 ? Colors.ForestGreen : ARGB(128,0,0,255);
end;

begin
  Window.SetSize(160,100);
  Window.Clear(Colors.White);
  SetPixels(50,60,2,2,CellColor);
  GraphWPF.SetPixels(60,70,-1,2,CellColor);
  SetPixels(63,73,4,0,CellColor);
  GraphWPF.SetPixels(80,85,1,1,(i,j) -> Colors.Purple);
  Writeln(Order);
  Window.Save('graph-wpf-set-pixels.png');
  Window.Close;
end.

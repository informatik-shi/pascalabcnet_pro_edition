uses GraphWPF;

var Order: string;
var Tile: array[,] of GColor;
function PositionX: real;
begin
  Order+='X';
  Result:=10;
end;
function PositionY: real;
begin
  Order+='Y';
  Result:=12;
end;
function SourcePixels: array[,] of GColor;
begin
  Order+='P';
  Result:=Tile;
end;

begin
  Window.SetSize(160,100);
  Window.Clear(Colors.White);
  Tile:=new GColor[4,3];
  Tile[0,0]:=Colors.Crimson;
  Tile[3,0]:=Colors.ForestGreen;
  Tile[1,1]:=Colors.DarkOrange;
  Tile[2,1]:=Colors.CornflowerBlue;
  Tile[1,2]:=ARGB(128,0,0,255);
  Tile[2,2]:=Colors.Purple;

  DrawPixels(PositionX,PositionY,SourcePixels);
  GraphWPF.DrawPixels(30,40,Tile,1,1,2,2);
  Writeln(Order,'|',Tile.GetLength(0),'|',Tile.GetLength(1));
  Window.Save('graph-wpf-pixels.png');
  Window.Close;
end.

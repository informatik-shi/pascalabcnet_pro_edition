uses GraphWPF;

var Count:=0;
function P(x,y:real):Point;
begin
  Count+=1;
  Result:=Pnt(x,y);
end;

begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Pen.Width:=2;
  Pen.Color:=Colors.ForestGreen;
  Writeln(Parameters.ArrowSizeAlong,'|',Parameters.ArrowSizeAcross);
  Arrow(30,40,130,40);
  GraphWPF.Parameters.ArrowSizeAlong:=16;
  Parameters.ArrowSizeAcross:=7;
  Arrow(P(30,100),P(150,100),Colors.Crimson);
  Writeln(Count,'|',Parameters.ArrowSizeAlong,'|',Parameters.ArrowSizeAcross);
  Arrow(55,160,55,160,Colors.Blue);
  Window.Save('graph-wpf-arrows.png');
  SetMathematicCoords(-4,4,false);
  Arrow(-2,1,2,1,Colors.CornflowerBlue);
  Window.Save('graph-wpf-arrows-math.png');
  Window.Close;
end.

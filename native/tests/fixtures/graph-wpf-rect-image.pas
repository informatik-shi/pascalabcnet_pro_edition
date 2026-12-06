uses GraphWPF;
var calls,colorCalls: integer;

function LeftLabel: GRect;
begin
  Inc(calls);
  Result:=Rect(28,18,120,54);
end;

function ExplicitColor: GColor;
begin
  Inc(colorCalls);
  Result:=Colors.Purple;
end;

begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Font.Name:='Arial';
  Font.Size:=20;
  Font.Color:=Colors.ForestGreen;
  DrawText(LeftLabel(),'Площадь',ExplicitColor(),Alignment.Center);
  var right: GraphWPF.GRect:=new GRect(151,65,136,54);
  Font.Color:=Colors.Crimson;
  DrawText(right,42,Colors.CornflowerBlue,Alignment.RightBottom);
  Writeln(right.X,'|',right.Y,'|',right.Width,'|',right.Height);
  Writeln(right.Left,'|',right.Top,'|',right.Right,'|',right.Bottom,'|',calls,'|',colorCalls);
  Window.Save('graph-wpf-rect.png');
  Window.Close;
end.

uses GraphWPF;
var calls: integer;

function LabelText: string;
begin
  Inc(calls);
  Result:='Привет, Qt!';
end;

begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Writeln(Font.Name,'|',Font.Size,'|',Font.Color.R);
  Font.Name:='Arial';
  Font.Size:=24;
  Font.Style:=FontStyle.Bold;
  Font.Color:=Colors.ForestGreen;
  TextOut(23,18,LabelText());
  Font.Style:=FontStyle.Normal;
  Font.Size:=20;
  TextOut(Pnt(35,71),'Программа',Colors.CornflowerBlue);
  TextOut(45,115,42,Colors.Crimson);
  TextOut(285,177,'Право',Colors.Purple,Alignment.RightBottom);
  TextOut(Pnt(229,104),'Угол',Colors.DarkOrange,Alignment.Center,-25);
  Writeln(Font.Name,'|',Font.Size,'|',Font.Color.G,'|',calls);
  Window.Save('graph-wpf-text.png');
  Window.Close;
end.

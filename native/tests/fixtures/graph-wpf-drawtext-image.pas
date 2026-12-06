uses GraphWPF;

begin
  Window.SetSize(320,200);
  Window.Clear(Colors.White);
  Font.Name:='Arial';
  Font.Size:=20;
  var sample:='Программа';
  Writeln(Round(TextWidth(sample)*100),'|',Round(TextHeight(sample)*100));
  Writeln(Round(TextWidth('42 ')*100),'|',Round(TextHeight('A'+#10+'Б')*100),'|',Round(TextHeight('')*100));
  Writeln(TextWidth('42 ')=TextWidth('42'));
  DrawText(24,16,134,48,'Левый',Colors.ForestGreen,Alignment.LeftCenter);
  DrawText(159,18,139,47,'Правый',Colors.CornflowerBlue,Alignment.RightBottom);
  DrawText(25,82,140,56,'Центр',Colors.DarkOrange,Alignment.Center,12);
  DrawText(289,180,-105,-40,42,Colors.Crimson);
  Window.Save('graph-wpf-drawtext.png');
  Window.Close;
end.

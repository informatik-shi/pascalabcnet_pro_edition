uses GraphABC;
type Paint=GraphABC.Color;
const pale=Color.AliceBlue;nothing=Color.Empty;
begin
  var empty:Color;Writeln(nothing,'|',nothing=empty,'|',nothing=ARGB(0,0,0,0));
  var colors:=new Color[1];Writeln(nothing=default(Color),'|',nothing=colors[0],'|',empty=colors[0],'|',nothing.Equals(colors[0]));
  Writeln(pale,'|',pale.GetHashCode,'|',pale.Equals(Paint.AliceBlue));
  Writeln(Paint.Aqua.Equals(clCyan),'|',Paint.Aqua.ToArgb=clCyan.ToArgb);
  var boxed:object:=Paint.AntiqueWhite;Writeln(boxed,'|',boxed.GetHashCode);
  Writeln(GraphABC.Color.LightSkyBlue,'|',Paint.Transparent.A,'|',nothing.Name);
end.
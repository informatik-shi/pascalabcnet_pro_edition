uses GraphWPF,GraphABC;
type Pixel=Point;
const origin=Point.Empty;standard=default(Pixel);
begin
  Writeln(Point.Empty.ToString,'|',GraphABC.Point.Empty.ToString,'|',origin=standard);
  var p:=Pixel.Empty;p.Offset(1,2);Writeln(origin.ToString,'|',p.ToString);
  var Point:=17;Writeln(Point,'|',GraphABC.Point.Empty.ToString);
end.

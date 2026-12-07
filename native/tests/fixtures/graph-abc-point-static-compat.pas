uses GraphABC;
type Pixel=GraphABC.Point;
const zero=Point.Empty;copied=zero;
var current:=Pnt(1,2);calls:=0;
function Change:object;
begin calls+=1;current:=Pnt(3,4);Result:=current;end;
begin
  Writeln(Point.Empty.ToString,'|',GraphABC.Point.Empty.ToString,'|',Pixel.Empty.IsEmpty);
  var ordinary:Point;Writeln(ordinary=zero,'|',copied.GetHashCode);
  var mutable:=Pixel.Empty;mutable.X:=7;Writeln(Point.Empty.X,'|',mutable.X);
  Writeln(Point.Equals(Pnt(1,2),Pnt(1,2)),'|',Pixel.Equals(nil,nil),'|',Point.Equals(Pnt(1,2),17));
  var compare:(object,object)->boolean:=Pixel.Equals;
  var standard:(object,object)->boolean:=object.Equals;
  Writeln(compare(Pnt(1,2),Pnt(1,2)),'|',compare.Equals(standard));
  Writeln(current.Equals(Change()),'|',current.ToString,'|',calls);
  current:=Pnt(1,2);Writeln(Point.Equals(current,Change()),'|',current.ToString,'|',calls);
  var box:object:=Point.Empty;Writeln(Point.Equals(box,Point.Empty),'|',Point.Empty.GetHashCode);
end.

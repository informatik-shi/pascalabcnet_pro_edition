uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-static-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

type Pixel=GraphABC.Point;
const zero=Point.Empty;copied=zero;
var current:=Pnt(1,2);calls:=0;
function Change:object;
begin calls+=1;current:=Pnt(3,4);Result:=current;end;
begin
  OracleRow(Point.Empty.ToString,'|',GraphABC.Point.Empty.ToString,'|',Pixel.Empty.IsEmpty);
  var ordinary:Point;OracleRow(ordinary=zero,'|',copied.GetHashCode);
  var mutable:=Pixel.Empty;mutable.X:=7;OracleRow(Point.Empty.X,'|',mutable.X);
  OracleRow(Point.Equals(Pnt(1,2),Pnt(1,2)),'|',Pixel.Equals(nil,nil),'|',Point.Equals(Pnt(1,2),17));
  var compare:(object,object)->boolean:=Pixel.Equals;
  var standard:(object,object)->boolean:=object.Equals;
  OracleRow(compare(Pnt(1,2),Pnt(1,2)),'|',compare.Equals(standard));
  OracleRow(current.Equals(Change()),'|',current.ToString,'|',calls);
  current:=Pnt(1,2);OracleRow(Point.Equals(current,Change()),'|',current.ToString,'|',calls);
  var box:object:=Point.Empty;OracleRow(Point.Equals(box,Point.Empty),'|',Point.Empty.GetHashCode);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

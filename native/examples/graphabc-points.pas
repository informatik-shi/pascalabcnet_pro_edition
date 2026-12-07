uses GraphABC;

begin
  var pointA:=Pnt(10,20);
  var pointB:=pointA;
  var textBefore:function:string:=pointA.ToString;
  pointA.Offset(5,-3);
  Writeln(pointA.ToString);
  Writeln(pointB.ToString);
  Writeln(textBefore());
end.

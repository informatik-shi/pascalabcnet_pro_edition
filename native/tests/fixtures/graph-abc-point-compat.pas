uses GraphABC;
begin
  var p:Point;Writeln(p.ToString,'|',p.IsEmpty,'|',p.GetHashCode);
  p:=Pnt(3,4);Writeln(p.ToString,'|',p.X,'|',p.Y,'|',p.IsEmpty,'|',p.GetHashCode);
  var copy:=p;p.X:=7;p.Y:=9;Writeln(p.ToString,'|',copy.ToString);
  p.Offset(-2,3);Writeln(p.ToString);p.Offset(Pnt(1,-2));Writeln(p.ToString);
  var packed:=new Point(65538);Writeln(packed.ToString);
  var signed:=new Point(-1);Writeln(signed.ToString);
  var wide:=new Point(integer.MinValue,integer.MaxValue);wide.Offset(-1,1);Writeln(wide.ToString);
  Writeln(p.Equals(Pnt(6,10)),'|',p.Equals(nil),'|',p.GetType.FullName);
  var reader:function:string:=p.ToString;var hashReader:function:integer:=p.GetHashCode;
  p.X:=99;Writeln(reader(),'|',hashReader(),'|',p.ToString);
  var move:procedure(dx,dy:integer):=p.Offset;move(1,2);Writeln(p.ToString);
  Writeln(p=copy,'|',p<>copy);
  var factory:function(x,y:integer):Point:=GraphABC.Pnt;Writeln(factory(8,9).ToString);
  var propertyInfo:=typeof(Point).GetProperty('X');Writeln(propertyInfo.PropertyType,'|',propertyInfo.CanRead,'|',propertyInfo.CanWrite);
  var names:='';foreach var item in typeof(Point).GetProperties do names+=item.Name+'|';Writeln(names);
end.

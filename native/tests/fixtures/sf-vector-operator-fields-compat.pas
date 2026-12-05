uses LinearAlgebraML;
type Box = class
 public data:=new Vector(Arr(1,2))+new Vector(Arr(3,4));
 static shared:Vector:=2*new Vector(Arr(3,4));
end;
begin var boxValue:=new Box;Writeln(boxValue.data,'|',Box.shared);end.

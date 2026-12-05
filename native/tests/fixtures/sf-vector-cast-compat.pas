uses LinearAlgebraML;
type Vec=Vector;
begin
  var a:=Vector(Arr(1,2));var b:=Vec(Arr(3.0,4.0));var c:=LinearAlgebraML.Vector(Arr(5,6));
  Writeln(a,'|',b,'|',c);
  var boxed:Object:=a;Writeln(Object(Vector(boxed))=boxed,'|',Vector(nil)=nil);
end.

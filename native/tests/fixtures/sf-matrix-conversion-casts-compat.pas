uses LinearAlgebraML;
type Table=Matrix;
begin
 var data:=Arr(Arr(1.0,2.0),Arr(3.0));var value:=Table(data);var boxed:Object:=value;var aliasValue:=Matrix(boxed);
 Writeln(value,'|',Object(value)=Object(aliasValue),'|',Table(nil)=nil,'|',LinearAlgebraML.Matrix(nil)=nil);
end.

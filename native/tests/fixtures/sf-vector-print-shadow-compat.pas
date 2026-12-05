uses LinearAlgebraML;
begin
  var PrintDelimDefault:string:='local';var values:=new Vector(Arr(1,2));
  values.Println;PABCSystem.PrintDelimDefault:=';';values.Println;
  Writeln(PrintDelimDefault);PABCSystem.PrintDelimDefault:=nil;values.Println;
end.

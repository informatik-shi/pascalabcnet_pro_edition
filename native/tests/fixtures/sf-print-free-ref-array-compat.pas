program SFPrintRefArrayReference;
uses SF,System.Collections.Generic;
type ObjectArray=array of Object;RefAction=procedure(var value:ObjectArray);
begin
  var a:RefAction:=SF.Pr;var b:RefAction:=SF.Pr;var values:=Arr(Object(7),Object('x'));a(values);Writeln('|',EqualityComparer&<RefAction>.Default.Equals(a,b));
end.
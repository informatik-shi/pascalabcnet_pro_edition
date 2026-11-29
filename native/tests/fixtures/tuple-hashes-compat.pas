program TupleHashes;
uses System,System.Collections.Generic;
procedure Show(value:Object);begin Writeln(EqualityComparer&<Object>.Default.GetHashCode(value));end;
begin
  Show((1,2));Show((1,2,3));Show((1,2,3,4));Show((1,2,3,4,5));Show((1,2,3,4,5,6));Show((1,2,3,4,5,6,7));
  Show((1,'word'));Show(((1,2),3));Show((StrToReal('NaN'),-0.0));
  var missing:string:=nil;Show((1,missing));
  Writeln(EqualityComparer&<(integer,integer)>.Default.GetHashCode((1,2)));
end.

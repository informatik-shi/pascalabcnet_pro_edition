program TupleInstanceHashes;
uses System;
type Pair=(integer,integer);
begin
 var first:Pair:=(1,2);Writeln(first.GetHashCode());
 var hash:()->integer:=first.GetHashCode;first:=(3,4);Writeln(hash(),'|',first.GetHashCode());
 var nested:=('hello',first);Writeln(nested.GetHashCode());
 var values:=(1.5,True,'hello');Writeln(values.GetHashCode());
 var missing:string:=nil;var withNil:=(missing,2);Writeln(withNil.GetHashCode());
end.
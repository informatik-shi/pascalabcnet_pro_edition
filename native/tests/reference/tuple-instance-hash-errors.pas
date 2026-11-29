program TupleInstanceHashErrors;
uses System;
type Pair=(integer,integer);
begin
 var absent:Pair:=nil;
 try var value:=absent.GetHashCode();except on failure:Exception do Writeln('direct|',failure.GetType.Name);end;
 try var method:()->integer:=absent.GetHashCode;Writeln('bound');except on failure:Exception do Writeln('saved|',failure.GetType.Name);end;
end.
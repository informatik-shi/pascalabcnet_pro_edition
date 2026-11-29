program TupleInstanceEqualsErrors;
uses System;
type Pair=(integer,string);
function Argument:Object;begin Writeln('argument');Result:=nil;end;
begin
 var absent:Pair:=nil;
 try var value:=absent.Equals(nil);except on failure:Exception do Writeln('direct|',failure.GetType.Name);end;
 try var method:Object->boolean:=absent.Equals;Writeln('bound');except on failure:Exception do Writeln('saved|',failure.GetType.Name);end;
 try var value:=absent.Equals(Argument());except on failure:Exception do Writeln('argument-call|',failure.GetType.Name);end;
end.
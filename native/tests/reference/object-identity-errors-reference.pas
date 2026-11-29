uses System;
function Missing:Object;begin Write('R');Result:=nil;end;
function Argument:Object;begin Write('A');Result:=1;end;
begin
 try Writeln(Missing().Equals(Argument()));except on e:Exception do Writeln(e.GetType.Name);end;
 var value:Object:=nil;
 try Writeln(value.GetHashCode);except on e:Exception do Writeln('hash-call|',e.GetType.Name);end;
 try var equalValue:Object->boolean:=value.Equals;Writeln('created');except on e:Exception do Writeln('equals-value|',e.GetType.Name);end;
 try var hashValue:()->integer:=value.GetHashCode;Writeln('created');except on e:Exception do Writeln('hash-value|',e.GetType.Name);end;
end.
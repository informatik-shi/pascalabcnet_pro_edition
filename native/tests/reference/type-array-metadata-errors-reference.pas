uses System;
type Fixed=array[1..2] of integer;
begin
 try Writeln(typeof(integer).GetArrayRank());except on e:Exception do Writeln('scalar|',e.GetType.Name);end;
 try Writeln(typeof(Fixed).GetArrayRank());except on e:Exception do Writeln('fixed|',e.GetType.Name);end;
 var missing:System.Type:=nil;
 try Writeln(missing.IsArray);except on e:Exception do Writeln('property|',e.GetType.Name);end;
 try Writeln(missing.GetElementType);except on e:Exception do Writeln('element|',e.GetType.Name);end;
 try var rank:()->integer:=missing.GetArrayRank;Writeln('created');except on e:Exception do Writeln('rank-value|',e.GetType.Name);end;
 try var element:()->System.Type:=missing.GetElementType;Writeln('created');except on e:Exception do Writeln('element-value|',e.GetType.Name);end;
end.
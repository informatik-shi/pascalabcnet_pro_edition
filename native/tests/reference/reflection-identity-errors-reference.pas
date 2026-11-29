uses System,System.Reflection;
function Missing:PropertyInfo;begin Write('R');Result:=nil;end;
function Argument:Object;begin Write('A');Result:=1;end;
begin
 try Writeln(Missing().Equals(Argument()));except on e:Exception do Writeln(e.GetType.Name);end;
 var propertyValue:PropertyInfo:=nil;var parameterValue:ParameterInfo:=nil;var memberValue:MemberInfo:=nil;
 try var equalValue:Object->boolean:=propertyValue.Equals;Writeln('created');except on e:Exception do Writeln('property|',e.GetType.Name);end;
 try var hashValue:()->integer:=parameterValue.GetHashCode;Writeln('created');except on e:Exception do Writeln('parameter|',e.GetType.Name);end;
 try var memberHash:()->integer:=memberValue.GetHashCode;Writeln('created');except on e:Exception do Writeln('member|',e.GetType.Name);end;
 try Writeln(parameterValue.Equals(nil));except on e:Exception do Writeln('parameter-call|',e.GetType.Name);end;
 try Writeln(memberValue.GetHashCode);except on e:Exception do Writeln('member-call|',e.GetType.Name);end;
end.
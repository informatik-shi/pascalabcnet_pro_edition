type Probe=class public
 function Equals(other:Object):boolean;override;begin Result:=True;end;
 function GetHashCode:integer;override;begin Result:=17;end;
end;
begin var value:Object:=new Probe;Writeln(value.Equals(1),'|',value.GetHashCode);end.
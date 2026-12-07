uses GraphABC;
var current:=clRed;calls:=0;getters:=0;
function Change:object;
begin calls+=1;current:=clBlue;Result:=clBlue;end;
type Holder=class
  function GetValue:Color;
  begin getters+=1;Result:=current;end;
  property Value:Color read GetValue;
end;
procedure CheckCopy(const value:Color);
begin Writeln(value.Equals(Change()),'|',value);end;
begin
  Writeln(current.Equals(Change()),'|',current,'|',calls);
  current:=clRed;Writeln(Color.Equals(current,Change()),'|',current,'|',calls);
  var instance:=new Holder;current:=clRed;Writeln(instance.Value.Equals(Change()),'|',getters,'|',calls);
  current:=clRed;var saved:object->boolean:=instance.Value.Equals;current:=clBlue;Writeln(saved(clRed),'|',getters);
  current:=clRed;CheckCopy(current);Writeln(current,'|',calls);
end.
var values:array of Object;calls,factories:integer;
function Source:array of Object;begin Inc(factories);Write('S');Result:=values;end;
type Item=class
public id:integer;
function ToString:string;override;
begin Inc(calls);if id=1 then begin values[1]:=Object('changed');PrintDelimDefault:=';';end;Result:=id.ToString;end;
end;
begin
  var first:=new Item;first.id:=1;var last:=new Item;last.id:=2;
  values:=Arr(Object(first),Object(last));Write(values);Writeln('|',calls);
  calls:=0;values:=Arr(Object(first),Object(last));PrintDelimDefault:='|';Print(values);Writeln('|',calls);
  calls:=0;values:=Arr(Object(first),Object(last));PrintDelimDefault:='|';Println(values);Writeln(calls);
  values:=Arr(Object(7),Object(8));Writeln(Source);Writeln(factories);
end.
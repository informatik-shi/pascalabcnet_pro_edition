program DefaultTextOverloadLookup;
type RequiredRecord=record
 function ToString(value:integer):string;begin Result:='arg'+value.ToString;end;
end;
OptionalRecord=record
 function ToString(value:integer:=3):string;begin Result:='optional'+value.ToString;end;
end;
RequiredClass=class
 public function ToString(value:integer):string;begin Result:='class'+value.ToString;end;
end;
begin
 var first:RequiredRecord;var second:OptionalRecord;var third:=new RequiredClass;
 Writeln(first.ToString,'|',second.ToString,'|',third.ToString);
 var a:()->string:=first.ToString;var b:()->string:=second.ToString;var c:()->string:=third.ToString;
 Writeln(a(),'|',b(),'|',c());
end.

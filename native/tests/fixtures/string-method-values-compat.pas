program StringMethodValues;
begin
  var text:='before';var show:()->string:=text.ToString;
  text:='after';Writeln(show());
  var flag:=true;var showFlag:()->string:=flag.ToString;flag:=false;Writeln(showFlag());
  var n:=12;var showNumber:string->string:=n.ToString;n:=99;Writeln(showNumber('D4'));
end.
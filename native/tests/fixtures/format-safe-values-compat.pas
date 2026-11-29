program SafeFormatValuesCompatibility;
type SafeFormatter=function(msg:string;args:array of Object):string;
function ChangeArguments:array of Object;
begin
  __CONFIG__['locale']:='en';Result:=new Object[1](8);
end;
procedure RunFormatters;
begin
  var safe:SafeFormatter:=PABCSystem.FormatSafe;
  Writeln(safe('число {0}!!number {0}',ChangeArguments));
  __CONFIG__['locale']:='ru';
  Writeln(safe('число {0}!!number {0}',new Object[1](9)));
end;
begin
  RunFormatters;
  Writeln(FormatSafe('bad {0:D2}',new Object[1](12.5)));
  Writeln(FormatSafe('bad {0:Q2}',new Object[1](42)));
  Writeln(FormatSafe('bad {0:R}',new Object[1](42)));
end.

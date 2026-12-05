program IniClassPropertyOutput;
uses IniFile;
type DerivedValue=class(TIniFile)
 public property Extra:integer read 5;
end;
begin var owner:=new DerivedValue;Writeln(owner);Writeln(Object(owner));end.

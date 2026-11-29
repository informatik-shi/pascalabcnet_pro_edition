program IniConstructorOverloads;
uses IniFile;
var calls:integer;
function NameValue:string;begin Inc(calls);Result:='ini-overload-argument.ini';end;
type BaseSettings=class(TIniFile)
 public number:integer:=2;
 constructor Create(name:string;value:integer);begin inherited Create(name);Inc(number,value);WriteInteger('s','n',number);end;
 constructor Create(name:string);begin inherited Create(name);number:=5;WriteInteger('s','n',number);end;
 end;
 InheritedSettings=class(BaseSettings) public marker:integer:=7;end;
 ExplicitSettings=class(InheritedSettings)
 public constructor Create(name:string;value,extra:integer);begin inherited Create(name,value);Inc(marker,extra);WriteInteger('s','m',marker);end;
 end;
 PlainSettings=class(TIniFile) public marker:integer:=9;end;
begin
 var first:=new BaseSettings('ini-overload-first.ini');Writeln(first.GetType.Name,'|',first.number,'|',first.ReadInteger('s','n',0),'|',first.FileName);
 var second:=new InheritedSettings('ini-overload-child.ini',3);Writeln(second.number,'|',second.marker,'|',second.ReadInteger('s','n',0));
 var third:=new ExplicitSettings('ini-overload-grand.ini',4,1);Writeln(third.number,'|',third.marker,'|',third.ReadInteger('s','n',0),'|',third.ReadInteger('s','m',0));
 var plain:=new PlainSettings('ini-overload-plain.ini');Writeln(plain.marker,'|',plain.FileName);
 var argument:=new BaseSettings(NameValue(),2);Writeln(calls,'|',argument.number);
 third.Save;var loaded:=new TIniFile('ini-overload-grand.ini');Writeln(loaded.ReadInteger('s','n',0),'|',loaded.ReadInteger('s','m',0));
end.
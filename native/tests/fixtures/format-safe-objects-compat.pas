program SafeFormatObjectsCompatibility;
type
  Printable=class
  public
    calls:integer;
    function ToString:string;override;
    begin calls+=1;Result:='item'+calls.ToString;end;
  end;
  Broken=class
  public
    function ToString:string;override;
    begin var zero:=0;Result:=(1 div zero).ToString;end;
  end;
  NullText=class
  public
    function ToString:string;override:=nil;
  end;
  Mutator=class
  public
    data:array of Object;
    function ToString:string;override;
    begin data[0]:='changed';data[1]:='next';Result:='first';end;
  end;
begin
  var item:=new Printable;
  Writeln(Format('{0}|{0:unused}',item));Writeln(item.calls);
  var values:=new Object[1](item);
  Writeln(FormatSafe('{0} / {9}',values));Writeln(item.calls);
  Writeln(FormatSafe('[{0}]',values));Writeln(item.calls);
  Writeln(FormatSafe('bad {0}',new Object[1](new Broken)));
  Writeln(FormatSafe('nil [{0}]',new Object[1](new NullText)));
  Writeln(FormatSafe('ok {0}',new Object[1](5)));
  var changing:=new Mutator;
  var liveArgs:=new Object[2](changing,'old');changing.data:=liveArgs;
  Writeln(Format('{0}|{1}|{0}',liveArgs));
end.

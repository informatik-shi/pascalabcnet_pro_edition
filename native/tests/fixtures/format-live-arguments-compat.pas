program FormatLiveArgumentsCompatibility;
type Mutator=class
public
  data:array of Object;
  function ToString:string;override;
  begin
    for var i:=0 to data.Length-1 do data[i]:='new'+i.ToString;
    Result:='first';
  end;
end;
begin
  var changing:=new Mutator;
  var values:=new Object[6](changing,'old1','old2','old3','old4','old5');changing.data:=values;
  Writeln(Format('{0}|{1}|{2}|{3}|{4}|{5}|{0}',values));
  values:=new Object[6](changing,'old1','old2','old3','old4','old5');changing.data:=values;
  Writeln(FormatSafe('{0}|{1}|{2}|{3}|{4}|{5}|{0}',values));
  values:=new Object[6](changing,'old1','old2','old3','old4','old5');changing.data:=values;
  var builder:=new StringBuilder;
  builder.AppendFormat('{0}|{1}|{2}|{3}|{4}|{5}|{0}',values);Writeln(builder.ToString);
end.

program ObjectJoinValues;
type
  Item=class
  public
    value:integer;
    constructor(number:integer);begin value:=number;end;
    function ToString:string;override;
    begin
      Writeln('render|',value);
      if value=1 then Result:=nil else Result:='item'+value.ToString;
    end;
  end;
begin
  Writeln('<',Seq&<Item>(new Item(1),nil,new Item(2)).JoinToString('|'),'>');
  var delimiter:string:=nil;Writeln(Seq&<Object>(1,2,3).JoinToString(delimiter));
  Writeln(Seq&<Object>(1.5,Single.Parse('NaN'),StrToReal('Infinity'),123bi).JoinToString('|'));
  Writeln(Seq(decimal.Parse('1.25')).JoinToString,'|',Seq(new System.Text.StringBuilder('fast')).JoinToString);
  var missing:string:=nil;Writeln(Seq((1,missing),(2,'word')).JoinToString('|'));
end.

program ObjectJoinErrors;
var zero:integer;
type
  Broken=class
  public
    function ToString:string;override;
    begin Writeln('render');Result:=(1 div zero).ToString;end;
  end;
  Item=class
  public
    function ToString:string;override;
  end;
var items:List<Item>;
function Item.ToString:string;
begin items.Add(Self);Result:='item';end;
begin
  try Writeln(Seq&<Broken>(new Broken).JoinToString);
  except on e:Exception do Writeln(e.GetType.Name);end;
  items:=new List<Item>;items.Add(new Item);
  try Writeln(items.JoinToString('|'));
  except on e:Exception do Writeln(e.GetType.Name);end;
  var missing:sequence of Object:=nil;
  try Writeln(missing.JoinToString);
  except on e:Exception do Writeln(e.GetType.Name);end;
end.

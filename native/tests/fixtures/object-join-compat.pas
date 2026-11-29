program ObjectJoinCompatibility;
type
  Row=record number:integer;end;
  Box=class
  public
    value:integer;
    constructor(number:integer);begin value:=number;end;
    function ToString:string;override;
    begin Result:='box'+value.ToString;end;
  end;
begin
  Writeln(Seq&<Object>(nil,1,'hello',true).JoinToString('|'));
  Writeln(Seq&<Object>(Arr(1,2),Arr('a','b')).JoinIntoString('|'));
  Writeln(Seq&<List<integer>>(new List<integer>(Arr(1,2))).JoinToString('|'));
  Writeln(Seq&<Object>(new Box(7),nil,new Box(9)).JoinToString('|'));
  Writeln(Seq&<Box>(new Box(4),nil,new Box(6)).JoinToString);
  var currentRow:Row;currentRow.number:=42;Writeln(Seq(currentRow).JoinToString('|'));
  Writeln(Seq((1,'a'),(2,'b')).JoinToString('|'));
  Writeln(Seq&<Object>(typeof(integer),typeof(string)).JoinToString('|'));
  Writeln('<',Seq&<Object>().JoinToString,'>');
end.

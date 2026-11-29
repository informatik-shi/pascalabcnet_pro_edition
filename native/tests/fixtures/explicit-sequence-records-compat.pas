program ExplicitSequenceRecords;
type
  Row=record number:integer;end;
  Box=class
    value:integer;
    constructor(number:integer);begin value:=number;end;
  end;
var calls:integer;source:array of integer;
function Input:array of integer;
begin Inc(calls);Result:=source;end;
begin
  var currentRow:Row;currentRow.number:=7;var rows:=Arr(currentRow);var saved:=Seq&<Row>(rows);rows[0].number:=99;
  Writeln(saved.First.number,'|',rows[0].number);
  var item:=new Box(5);var items:=Arr(item);var objects:=Seq&<Box>(items);items[0]:=new Box(8);item.value:=6;
  Writeln(objects.First=item,'|',objects.First.value,'|',items[0].value);
  source:=Arr(3,4);calls:=0;var values:=Seq&<integer>(Input());source[0]:=30;Writeln(calls,'|',values.JoinToString(','));
  Writeln(Seq&<string>(nil).Count,'|',Seq&<string>(nil).First=nil);
  var missing:array of string:=nil;Writeln(Seq&<Object>(missing).Count,'|',Seq&<Object>(missing).First=nil);
  var numbers:=Arr(1,2);Writeln(Seq&<Object>(numbers).Count,'|',Seq&<Object>(numbers).First.GetType.Name);
end.

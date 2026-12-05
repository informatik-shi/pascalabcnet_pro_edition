program SFDefaultReference;
uses SF;
type Item=record number:integer;values:array of integer;end;
     Own=class
       function DefIfE(value:integer):integer:=value+70;
     end;
var visits:integer;
function Visit(value:integer):integer;begin Inc(visits);Result:=value;end;
function Fallback:integer;begin Write('F');Result:=9;end;
begin
  var empty:=new integer[0];Writeln(empty.DefIfE(7).JtS(','));
  var values:=Arr(1,2);var q:=values.DefIfE(Fallback);values[0]:=3;Writeln('|',q.JtS(','));
  var list:=new List<integer>;var live:=list.DefIfE(8);Writeln(live.Single);list.Add(4);Writeln(live.Single);list.Clear;Writeln(live.Single);
  var deferred:=values.Sel(Visit).DefIfE(7);Writeln(visits);Writeln(deferred.JtS(','),'|',visits);Writeln(deferred.JtS(','),'|',visits);
  var records:=new Item[0];var itemValue:Item;itemValue.number:=5;itemValue.values:=Arr(1);var recordsQuery:=records.DefIfE(itemValue);itemValue.number:=6;itemValue.values[0]:=2;Writeln(recordsQuery.First.number,'|',recordsQuery.First.values[0]);
  var text:='';Writeln(text.DefIfE('x').Single);var strings:=new string[0];Writeln(strings.DefIfE(nil).Single=nil);
  var fixedValues:array[2..3] of integer:=(1,2);var fixedQuery:=fixedValues.DefIfE(0);fixedValues[2]:=7;Writeln(fixedQuery.JtS(','));
  var instance:=new Own;Writeln(instance.DefIfE(2));
end.
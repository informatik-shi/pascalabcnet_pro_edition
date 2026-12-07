uses GraphABC;
var calls:=0;
function MakePoint:Point;begin calls+=1;Result:=Pnt(calls,calls+1);end;
function MakeTuple:(integer,integer);begin calls+=1;Result:=(calls,calls+1);end;
procedure ShowPoint(p:Point);begin Writeln(p.ToString);end;
procedure ShowTuple(t:(integer,integer));begin Writeln(t.Item1,'|',t.Item2);end;
begin
  var pair:=(1,2);var p:Point:=pair;var t:(integer,integer):=p;
  Writeln(p.ToString,'|',t.Item1,'|',t.Item2);
  p:=MakeTuple();t:=MakePoint();Writeln(p.ToString,'|',t.Item1,'|',t.Item2,'|',calls);
  var argument:=(3,4);ShowPoint(argument);ShowTuple(Pnt(7,8));
  var first:(integer,integer):=p;var second:(integer,integer):=p;
  Writeln((object(first)=object(second)),'|',first.Equals(second));
end.

uses GraphABC;
var writer:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage250-point-tuples-oracle\original.out',false,new System.Text.UTF8Encoding(false));calls:=0;
function MakePoint:Point;begin calls+=1;Result:=Pnt(calls,calls+1);end;
function MakeTuple:(integer,integer);begin calls+=1;Result:=(calls,calls+1);end;
procedure ShowPoint(p:Point);begin writer.WriteLine(p.ToString);end;
procedure ShowTuple(t:(integer,integer));begin writer.WriteLine(t.Item1.ToString+'|'+t.Item2.ToString);end;
begin
 var pair:=(1,2);var p:Point:=pair;var t:(integer,integer):=p;writer.WriteLine(p.ToString+'|'+t.Item1.ToString+'|'+t.Item2.ToString);
 p:=MakeTuple();t:=MakePoint();writer.WriteLine(p.ToString+'|'+t.Item1.ToString+'|'+t.Item2.ToString+'|'+calls.ToString);
 var argument:=(3,4);ShowPoint(argument);ShowTuple(Pnt(7,8));
 var first:(integer,integer):=p;var second:(integer,integer):=p;writer.WriteLine((object(first)=object(second)).ToString+'|'+first.Equals(second).ToString);
 var missing:(integer,integer):=nil;try p:=missing;writer.WriteLine(p.ToString);except on e:Exception do writer.WriteLine(e.GetType.Name);end;
 writer.Close;CloseWindow;
end.
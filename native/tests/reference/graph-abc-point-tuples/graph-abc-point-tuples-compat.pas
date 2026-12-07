uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-tuples-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

var calls:=0;
function MakePoint:Point;begin calls+=1;Result:=Pnt(calls,calls+1);end;
function MakeTuple:(integer,integer);begin calls+=1;Result:=(calls,calls+1);end;
procedure ShowPoint(p:Point);begin OracleRow(p.ToString);end;
procedure ShowTuple(t:(integer,integer));begin OracleRow(t.Item1,'|',t.Item2);end;
begin
  var pair:=(1,2);var p:Point:=pair;var t:(integer,integer):=p;
  OracleRow(p.ToString,'|',t.Item1,'|',t.Item2);
  p:=MakeTuple();t:=MakePoint();OracleRow(p.ToString,'|',t.Item1,'|',t.Item2,'|',calls);
  var argument:=(3,4);ShowPoint(argument);ShowTuple(Pnt(7,8));
  var first:(integer,integer):=p;var second:(integer,integer):=p;
  OracleRow((object(first)=object(second)),'|',first.Equals(second));
__oracleWriter.Close;GraphABC.CloseWindow;
end.

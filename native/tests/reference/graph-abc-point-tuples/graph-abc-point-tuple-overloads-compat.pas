uses GraphABC;
var __oracleWriter:=new System.IO.StreamWriter('C:\Users\PC\Documents\ChatGPT\PascalAbc.Net Кастомная сборка\native\build\stage238-graphabc-oracle\graph-abc-point-tuple-overloads-compat.out',false,new System.Text.UTF8Encoding(false));
procedure OracleRow(params values:array of object);
begin
  foreach var value in values do __oracleWriter.Write(value);
  __oracleWriter.WriteLine;__oracleWriter.Flush;
end;

function Pick(p:Point):string:='point';
function Pick(o:object):string:='object';
function Exact(p:Point):string:='point';
function Exact(t:(integer,integer)):string:='tuple';
begin
  var t:=(1,2);var p:=Pnt(3,4);
  OracleRow(Pick(t),'|',Pick(p),'|',Exact(t),'|',Exact(p));
  var convertPoint:function(value:Point):(integer,integer):=x->x;
  var convertTuple:function(value:(integer,integer)):Point:=x->x;
  OracleRow(convertPoint(p).Item1,'|',convertTuple(t).ToString);
__oracleWriter.Close;GraphABC.CloseWindow;
end.

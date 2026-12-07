uses GraphABC;
function Pick(p:Point):string:='point';
function Pick(o:object):string:='object';
function Exact(p:Point):string:='point';
function Exact(t:(integer,integer)):string:='tuple';
begin
  var t:=(1,2);var p:=Pnt(3,4);
  Writeln(Pick(t),'|',Pick(p),'|',Exact(t),'|',Exact(p));
  var convertPoint:function(value:Point):(integer,integer):=x->x;
  var convertTuple:function(value:(integer,integer)):Point:=x->x;
  Writeln(convertPoint(p).Item1,'|',convertTuple(t).ToString);
end.

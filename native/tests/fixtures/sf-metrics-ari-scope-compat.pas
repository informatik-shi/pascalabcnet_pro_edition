uses MetricsABC;
type Labels=array of integer;
type Holder=class
 public
 function AdjustedRandIndex(a,b:Labels):real:=123;
end;
procedure Shadow;
begin var Metrics:=new Holder;Writeln(Metrics.AdjustedRandIndex(Arr(0),Arr(0)));end;
function First:Labels;begin Write('A');Result:=Arr(0,0,1,1);end;
function Second:Labels;begin Write('B');Result:=Arr(9,8,9,8);end;
begin
 var saved:(Labels,Labels)->real:=MetricsABC.Metrics.AdjustedRandIndex;
 var inferred:=Metrics.AdjustedRandIndex;
 var a:=Arr(integer.MaxValue,integer.MinValue,integer.MaxValue,integer.MinValue);var b:=Arr(7,7,-9,-9);
 Writeln(saved(a,b).ToString('G17'),'|',saved(a,b)=inferred(a,b));
 Writeln(Metrics.AdjustedRandIndex(First(),Second()).ToString('G17'));
 Writeln(a.JoinIntoString(','),'|',b.JoinIntoString(','));
 Shadow;
end.

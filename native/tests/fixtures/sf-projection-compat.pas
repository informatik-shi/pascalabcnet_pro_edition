program SFProjectionReference;
uses SF;
var calls:integer;
function Project(x:integer):integer;
begin Inc(calls);Result:=x*10;end;
begin
  var a:=Arr(1,2,3);var q:=a.Sel(Project);Writeln(calls);a[1]:=5;Writeln(q.JtS(','),'|',calls);
  Writeln(a.Sel((x,i)->x+i).JtS(','));
  Writeln(a.Wh(x->x>2).JtS(','));
  Writeln(a.Wh((x,i)->i mod 2=0).JtS(','));
  Writeln(a.SelM(x->Arr(x,-x)).JtS(','));
  Writeln(a.Sel(x->x.ToString).JtS('|'));
end.
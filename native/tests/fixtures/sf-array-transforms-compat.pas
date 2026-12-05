program SFArrayTransformsReference;
uses SF;
var calls:integer;
function TransformValue(x:integer):integer;
begin Inc(calls);Result:=x*2;end;
begin
  var a:=Arr(1,2,3);var b:=a.Tr(TransformValue);Writeln(b.JtS(','),'|',a.JtS(','),'|',calls);
  Writeln(a.Filt(x->x mod 2=1).JtS(','));
  var q:=a.Rev;a[0]:=7;Writeln(q.JtS(','),'|',a.JtS(','));
  Tr(a,x->x+1);Writeln(a.JtS(','));
  Rev(a);Writeln(a.JtS(','));
end.
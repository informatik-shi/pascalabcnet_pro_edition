program SFCombinatoricsStateReference;
uses SF;
var calls:integer;
function Visit(x:integer):integer;
begin Inc(calls);Result:=x;end;
begin
  var a:=Arr(1,2,3);var p:=a.Prm(2);var c:=a.Cmb(2);var power:=a.Cart(2);a[0]:=7;
  Writeln(p.First.JtS(''),'|',c.First.JtS(''),'|',power.First.JtS(''));
  var source:=a.Sel(Visit);var q:=source.Prm(2);Writeln(calls);a[0]:=9;Writeln(q.First.JtS(''),'|',calls);
  var b:=Arr(1,2,3);var bseq:sequence of integer:=b;var combinations:=bseq.Cmb(2);b[0]:=8;Writeln(combinations.First.JtS(''));
end.
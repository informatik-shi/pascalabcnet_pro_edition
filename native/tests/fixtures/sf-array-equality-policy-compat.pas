program SFArrayEqualityPolicyReference;
uses SF;
var comparisons:integer;
type Item=class
public
  function Equals(other:Object):boolean;override;
  begin Inc(comparisons);Result:=other<>nil;end;
end;
function AddOne(n:integer):integer:=n+1;
begin
  var a:=new Item;var b:=new Item;var first:=Arr(a);var second:=Arr(b);
  Writeln(first.Eq(first),'|',comparisons);Writeln(first.Eq(second),'|',comparisons);
  var x:Object:=7;var y:Object:=7;var ox:=Arr(x);var oy:=Arr(y);Writeln(ox.Eq(oy));
  var f:integer->integer:=AddOne;var g:integer->integer:=AddOne;
  var fa:=Arr(f);var fb:=Arr(g);Writeln(f=g,'|',fa.Eq(fb));
  var realValues:=Arr(Double.NaN,0.0);Writeln(realValues.Eq(Arr(Double.NaN,-0.0)));
end.
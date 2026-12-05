program SFCombinatoricsReference;
uses SF;
begin
  var a:=Arr(1,2,3);
  Writeln(a.Prm.Take(3).Sel(x->x.JtS('')).JtS('|'));
  Writeln(a.Prm(2).Sel(x->x.JtS('')).JtS('|'));
  Writeln(a.Cmb(2).Sel(x->x.JtS('')).JtS('|'));
  Writeln(a.Cart(2).Sel(x->x.JtS('')).JtS('|'));
  var text:='abc';Writeln(text.Prm.Take(3).JtS('|'));Writeln(text.Prm(2).JtS('|'));Writeln(text.Cmb(2).JtS('|'));Writeln(text.Cart(2).JtS('|'));
  Writeln(a.Cart(Arr('x','y')).Sel(t->t.Item1+''+t.Item2).JtS('|'));
  Writeln(a.Cart(Arr(10,20),(x,y)->x+y).JtS(','));
end.
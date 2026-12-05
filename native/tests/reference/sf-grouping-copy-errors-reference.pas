uses SF,System.Linq,System.Collections.Generic;
type ItemsView=IList<integer>;CollectionView=ICollection<integer>;
var trace:string;
function NextIndex:integer;begin trace+='I';Result:=-1;end;
function NextValue:integer;begin trace+='V';Result:=8;end;
begin
  var items:=ItemsView(Arr(1,2,3).GrBy(value->0).First);var collection:CollectionView:=items;
  var missing:array of integer;try collection.CopyTo(missing,0);except on e:System.Exception do Writeln(e.GetType.Name);end;
  var small:=new integer[2];try collection.CopyTo(small,0);except on e:System.Exception do Writeln(e.GetType.Name);end;
  var target:=new integer[4];try collection.CopyTo(target,-1);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try collection.CopyTo(target,5);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items[NextIndex()]:=NextValue();except on e:System.Exception do Writeln(trace,'|',e.GetType.Name);end;
  try items.RemoveAt(-1);except on e:System.Exception do Writeln(e.GetType.Name);end;
end.
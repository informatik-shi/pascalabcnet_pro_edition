uses SF,System.Linq,System.Collections.Generic;
type ItemsView=IList<integer>;CollectionView=ICollection<integer>;
begin
  var entry:=Arr(1,2,1,3).GrBy(value->value mod 2).First;var items:=ItemsView(entry);var collection:CollectionView:=items;
  Writeln(collection.Count,'|',collection.IsReadOnly,'|',items[0],'|',items[2]);
  Writeln(items.Contains(3),'|',items.Contains(9),'|',items.IndexOf(1),'|',items.IndexOf(9));
  var target:=Arr(9,9,9,9,9);collection.CopyTo(target,1);Writeln(target);
  try items.Add(7);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items.Remove(1);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items.Clear;except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items.Insert(0,7);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items.RemoveAt(0);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try items[0]:=7;except on e:System.Exception do Writeln(e.GetType.Name);end;
  try Writeln(items[-1]);except on e:System.Exception do Writeln(e.GetType.Name);end;
  try Writeln(items[3]);except on e:System.Exception do Writeln(e.GetType.Name);end;
  Writeln(entry.ToArray);
end.
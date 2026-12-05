uses SF,System.Linq,System.Collections.Generic;
type ItemsView=IList<integer>;CollectionView=ICollection<integer>;
begin
  var entry:=Arr(1,2,1,3).GrBy(value->value mod 2).First;var items:=ItemsView(entry);var collection:CollectionView:=items;
  Writeln(collection.Count,'|',collection.IsReadOnly,'|',items[0],'|',items[2]);
  Writeln(items.Contains(3),'|',items.Contains(9),'|',items.IndexOf(1),'|',items.IndexOf(9));
  var target:=Arr(9,9,9,9,9);collection.CopyTo(target,1);Writeln(target);
  var cursor:IEnumerator<integer>:=items.GetEnumerator;Writeln(cursor.GetType.Name);Writeln(cursor.MoveNext);cursor.Dispose;Writeln(cursor.MoveNext,'|',cursor.Current);
  var snapshot:=entry.ToArray;snapshot[0]:=99;Writeln(entry.First,'|',items[0],'|',entry.GetType.GetProperties.Length);
  Writeln(Object(entry)=Object(items));
end.
uses SF,System.Linq;
type G=IGrouping<integer,integer>;
begin
  var groups:=Arr(1,2,3).GroupBy(value->value mod 2);var cursor:=groups.GetEnumerator;
  Writeln(cursor.Current=nil);Writeln(cursor.MoveNext,'|',cursor.Current.Key);
  var entry:=cursor.Current;var typedItems:System.Collections.Generic.IEnumerable<integer>:=entry;var inner:=typedItems.GetEnumerator;Writeln(inner.Current);
  while inner.MoveNext do Write(inner.Current,';');Writeln('|',inner.Current);inner.Dispose;Writeln(inner.Current);
  cursor.Dispose;Writeln(cursor.Current=entry,'|',cursor.MoveNext);
  Writeln(integer(typeof(G).GetProperty('Key').GetValue(entry)));
  var typed:System.Collections.Generic.IEnumerator<integer>:=entry.GetEnumerator;Writeln(typed.MoveNext,'|',typed.Current);
end.
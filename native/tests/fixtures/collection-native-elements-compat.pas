program CollectionNativeElements;
uses System,System.Collections.Generic,System.Text,Collections;
begin
 var types:=new Collections.Stack<System.Type>;types.Push(typeof(integer));Writeln('type|',types.ToString);
 var sets:=new DynArray<HashSet<integer>>;sets.Add(new HashSet<integer>);Writeln('hashset|',sets.ToString);
 var dictionaries:=new SimpleSet<Dictionary<integer,string>>;dictionaries.Add(new Dictionary<integer,string>);Writeln('dictionary|',dictionaries.ToString);
 var sortedSets:=new Collections.Queue<SortedSet<integer>>;sortedSets.Enqueue(new SortedSet<integer>);Writeln('sortedset|',sortedSets.ToString);
 var sortedMaps:=new DynArray<SortedDictionary<integer,string>>;sortedMaps.Add(new SortedDictionary<integer,string>);Writeln('sortedmap|',sortedMaps.ToString);
 var sortedLists:=new Collections.LinkedList<SortedList<integer,string>>;sortedLists.AddLast(new SortedList<integer,string>);Writeln('sortedlist|',sortedLists.ToString);
 var guids:=new Collections.Stack<Guid>;guids.Push(Guid.Empty);Writeln('guid|',guids.ToString);
 var decimals:=new DynArray<Decimal>;decimals.Add(new Decimal(1.25));Writeln('decimal|',decimals.ToString);
 var builder:=new StringBuilder('A');var builders:=new DynArray<StringBuilder>;builders.Add(builder);var saved:()->string:=builders.ToString;
 builder.Append('B');Writeln('saved|',saved());builder.Append('C');Writeln('live|',builders.ToString);
end.

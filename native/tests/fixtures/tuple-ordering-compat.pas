program TupleOrdering;
uses System,System.Collections.Generic;
type Pair=(integer,string);
begin
  var compare:=Comparer&<Pair>.Default;
  Writeln(compare.Compare((1,'bb'),(1,'cc')),'|',compare.Compare((1,'zz'),(2,'aa')),'|',compare.Compare((2,'aa'),(1,'zz')));
  var first:Pair:=(1,'word');var same:Pair:=(1,'word');
  Writeln(Comparer&<Object>.Default.Compare(Object(first),Object(same)));
  var missing:Pair:=nil;Writeln(compare.Compare(missing,first),'|',compare.Compare(first,missing),'|',compare.Compare(missing,missing));
  var values:=new List<Pair>(Arr&<Pair>((2,'aa'),(1,'bb'),(1,'aa')));values.Sort;Writeln(values.JoinToString('|'));
  var nestedFirst:=((1,'aa'),2);var nestedSecond:=((1,'bb'),1);Writeln(Comparer&<Object>.Default.Compare(Object(nestedFirst),Object(nestedSecond)));
  var objects:=new SortedSet<Object>(Arr&<Object>((2,'xx'),(1,'yy'),(1,'yy')));Writeln(objects.JoinToString('|'));
end.

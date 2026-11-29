program TupleOrderingErrors;
uses System,System.Collections.Generic;
type Row=record number:integer;end;Pair=(integer,Row);
  GenericItem=class(IComparable<GenericItem>)
  public function CompareTo(other:GenericItem):integer;begin Result:=0;end;end;
  ItemPair=(integer,GenericItem);
begin
  var firstRow:Row;var secondRow:Row;var first:Pair:=(1,firstRow);var second:Pair:=(1,secondRow);
  try Writeln(Comparer&<Pair>.Default.Compare(first,second));
  except on failure:Exception do Writeln(failure.GetType.Name);end;
  var early:Pair:=(0,firstRow);Writeln(Comparer&<Pair>.Default.Compare(early,second));
  Writeln(Comparer&<Pair>.Default.Compare(first,first));
  var a:ItemPair:=(1,new GenericItem);var b:ItemPair:=(1,new GenericItem);
  try Writeln(Comparer&<ItemPair>.Default.Compare(a,b));
  except on failure:Exception do Writeln(failure.GetType.Name);end;
  try Writeln(Comparer&<Object>.Default.Compare(Object((1,'word')),Object((1,2))));
  except on failure:Exception do Writeln(failure.GetType.Name);end;
end.

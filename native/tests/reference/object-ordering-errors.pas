program ObjectOrderingErrors;
uses System,System.Collections.Generic;
type E=(A,B);F=(C,D);Row=record number:integer;end;
  GenericItem=class(IComparable<GenericItem>)
  public
    function CompareTo(other:GenericItem):integer;begin Result:=0;end;
  end;
begin
  for var i:=0 to 4 do try
    case i of
      0:Writeln(Comparer&<Object>.Default.Compare(Object(1),Object(int64(1))));
      1:Writeln(Comparer&<Object>.Default.Compare(Object(E.A),Object(F.C)));
      2:begin var firstRow:Row;var secondRow:Row;Writeln(Comparer&<Object>.Default.Compare(firstRow,secondRow));end;
      3:Writeln(Comparer&<Object>.Default.Compare(Arr(1),Arr(1)));
      4:Writeln(Comparer&<Object>.Default.Compare(new GenericItem,new GenericItem));
    end;
  except on failure:Exception do Writeln(failure.GetType.Name);end;
  Writeln(Comparer&<GenericItem>.Default.Compare(new GenericItem,new GenericItem));
end.

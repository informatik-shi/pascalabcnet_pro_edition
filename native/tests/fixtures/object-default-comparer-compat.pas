program ObjectDefaultComparer;
uses System,System.Collections.Generic;
type E=(A,B);Row=record number:integer;end;
procedure Check(first,second:Object);
begin
  var comparer:=EqualityComparer&<Object>.Default;var same:=comparer.Equals(first,second);Write(same);
  if same then Writeln('|',comparer.GetHashCode(first)=comparer.GetHashCode(second)) else Writeln('|-');
end;
begin
  Check(1,1);Check(1,int64(1));Check('text','text');Check(E.A,E.A);Check(E.A,0);
  var firstRow:Row;firstRow.number:=4;var secondRow:Row;secondRow.number:=4;Check(firstRow,secondRow);
  Check((1,'word'),(1,'word'));Check(decimal.Parse('1.0'),decimal.Parse('1.00'));
  Check(nil,nil);Check(nil,'');
end.

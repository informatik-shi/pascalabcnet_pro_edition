program ObjectValueHashing;
type E=(A,B);F=(C,D);Row=record number:integer;end;
procedure Report(values:array of Object);
begin
  var seen:=new HashSet<Object>;var added:=new List<boolean>;
  foreach var value in values do added.Add(seen.Add(value));
  Writeln(added.JoinToString('|'));Writeln(seen.Count);
end;
begin
  Report(Arr&<Object>(1,1,int64(1),int64(1),1.0,1.0,'text','text',true,true,'a','a',123bi,123bi,nil,nil,''));
  Report(Arr&<Object>(E.A,E.A,E.B,F.C,0));
  var firstRow:Row;firstRow.number:=1;var secondRow:Row;secondRow.number:=1;var lastRow:Row;lastRow.number:=2;
  Report(Arr&<Object>(firstRow,secondRow,lastRow));
  Report(Arr&<Object>((1,'text'),(1,'text'),(2,'text')));
  Report(Arr&<Object>(Single.Parse('NaN'),Single.Parse('NaN'),StrToReal('NaN'),StrToReal('NaN'),0.0,-0.0));
  Report(Arr&<Object>(decimal.Parse('1.0'),decimal.Parse('1.00'),decimal.Parse('2.0')));
  var currentList:=new List<integer>;Report(Arr&<Object>(currentList,currentList,new List<integer>));
end.

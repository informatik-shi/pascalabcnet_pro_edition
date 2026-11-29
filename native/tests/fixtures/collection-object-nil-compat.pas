program CollectionObjectNil;
type IHash=HashSet<integer>;IOrdered=SortedSet<integer>;
  IDict=Dictionary<string,integer>;ISortedDict=SortedDictionary<string,integer>;ISortedList=SortedList<string,integer>;
begin
  var missing:Object:=nil;Writeln(IHash(missing)=nil);Writeln(IOrdered(missing)=nil);
  Writeln(IDict(missing)=nil);Writeln(ISortedDict(missing)=nil);Writeln(ISortedList(missing)=nil);
end.

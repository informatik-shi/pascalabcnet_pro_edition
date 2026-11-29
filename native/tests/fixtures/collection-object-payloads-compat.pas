program CollectionObjectPayloads;
type IHash=HashSet<integer>;IOrdered=SortedSet<integer>;
  IDict=Dictionary<string,integer>;ISortedDict=SortedDictionary<string,integer>;ISortedList=SortedList<string,integer>;
procedure Show(value:Object);begin Writeln(value.GetType.Name,'|',value.ToString);end;
begin
  var hash:=new IHash;hash.Add(1);var hashBox:Object:=hash;IHash(hashBox).Add(2);Show(hashBox);Writeln(hash.Count);
  var ordered:=new IOrdered;ordered.Add(1);var orderedBox:Object:=ordered;IOrdered(orderedBox).Add(2);Show(orderedBox);Writeln(ordered.Count);
  var dict:=new IDict;dict.Add('one',1);var dictBox:Object:=dict;IDict(dictBox).Add('two',2);Show(dictBox);Writeln(dict['two']);
  var sortedDict:=new ISortedDict;sortedDict.Add('one',1);var sortedDictBox:Object:=sortedDict;ISortedDict(sortedDictBox).Add('two',2);Show(sortedDictBox);Writeln(sortedDict['two']);
  var sortedList:=new ISortedList;sortedList.Add('one',1);var sortedListBox:Object:=sortedList;ISortedList(sortedListBox).Add('two',2);Show(sortedListBox);Writeln(sortedList['two']);
end.

uses System.Collections.Generic;
type Numbers=IList<integer>;Bag=ICollection<integer>;
begin
  var data:=Arr(1,2);var items:Numbers:=data;var arrayObject:Object:=items;
  Writeln(arrayObject.GetType.Name,'|',(arrayObject=Object(data)));
  var list:=new List<integer>;list.Add(7);var collection:Bag:=list;var listObject:Object:=collection;var restored:=Bag(listObject);
  Writeln(listObject.GetType.Name,'|',restored.Count,'|',(listObject=Object(list)));
  var missing:Bag;Writeln(Object(missing)=nil);var nilObject:Object:=nil;var missingItems:=Numbers(nilObject);Writeln(missingItems=nil);
end.
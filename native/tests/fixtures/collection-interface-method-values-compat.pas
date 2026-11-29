uses System,System.Collections.Generic;
type TryFind=function(key:integer;var value:string):boolean;
 CopyValues=procedure(values:array of integer;start:integer);
begin
 var values:=new List<integer>;var collection:ICollection<integer>:=values;
 var add:integer->():=collection.Add;var containsValue:integer->boolean:=collection.Contains;
 add(4);add(7);Writeln(values.Count,'|',containsValue(4),'|',containsValue(9));
 var copy:CopyValues:=collection.CopyTo;var target:=new integer[4];copy(target,1);Writeln(target[1],'|',target[2]);
 var list:IList<integer>:=values;var index:integer->integer:=list.IndexOf;var insertValue:(integer,integer)->():=list.Insert;
 insertValue(1,5);Writeln(index(5),'|',values[1]);var removeAt:integer->():=list.RemoveAt;removeAt(0);Writeln(values[0],'|',values.Count);
 var clear:()->():=collection.Clear;collection:=nil;clear();Writeln(values.Count);
 var dict:=new Dictionary<integer,string>;dict.Add(1,'one');var mapping:IDictionary<integer,string>:=dict;
 var find:TryFind:=mapping.TryGetValue;var text:string;Writeln(find(1,text),'|',text);Writeln(find(2,text),'|',text=nil);
 var addPair:(integer,string)->():=mapping.Add;addPair(2,'two');var removeKey:integer->boolean:=mapping.Remove;Writeln(removeKey(1),'|',dict.Count,'|',dict[2]);
 var hash:=new HashSet<integer>;var setView:ISet<integer>:=hash;var addSet:integer->boolean:=setView.Add;var containsSet:integer->boolean:=setView.Contains;Writeln(addSet(3),'|',addSet(3),'|',containsSet(3));
 var unionValue:(sequence of integer)->():=setView.UnionWith;unionValue(Arr(5,7));Writeln(hash.Count,'|',containsSet(7));
end.
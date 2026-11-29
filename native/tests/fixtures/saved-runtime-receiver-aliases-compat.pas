program SavedRuntimeReceiverAliases;
uses System,System.Collections.Generic;
type TypeFunction=()->System.Type;
begin
 var comparer:=EqualityComparer&<TypeFunction>.Default;
 var values:=Arr(1,2);var sequenceView:sequence of integer:=values;
 var a:TypeFunction:=values.GetType;var b:TypeFunction:=sequenceView.GetType;
 Writeln(comparer.Equals(a,b),'|',comparer.GetHashCode(a)=comparer.GetHashCode(b));
 var owner:=new List<integer>;var listView:sequence of integer:=owner;
 var c:TypeFunction:=owner.GetType;var d:TypeFunction:=listView.GetType;
 Writeln(comparer.Equals(c,d),'|',comparer.GetHashCode(c)=comparer.GetHashCode(d));
 var descriptor:=typeof(integer);var boxed:Object:=descriptor;
 var e:TypeFunction:=descriptor.GetType;var f:TypeFunction:=boxed.GetType;var g:TypeFunction:=typeof(string).GetType;
 Writeln(comparer.Equals(e,f),'|',comparer.Equals(e,g));
 Writeln((new HashSet<TypeFunction>(Arr(a,b,c,d,e,f,g))).Count);
end.

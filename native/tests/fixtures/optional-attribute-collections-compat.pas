uses System,System.Runtime.InteropServices;
begin
 var a:=new OptionalAttribute;
 var b:=new OptionalAttribute;
 var typedSet:=new HashSet<OptionalAttribute>;
 Writeln(typedSet.Add(a),'|',typedSet.Add(b),'|',typedSet.Count);
 var boxedSet:=new HashSet<Object>;
 Writeln(boxedSet.Add(a),'|',boxedSet.Add(b),'|',boxedSet.Count);
 var dictionary:=new Dictionary<Attribute,integer>;
 dictionary.Add(a,7);
 Writeln(dictionary.ContainsKey(b),'|',dictionary[b]);
 Writeln(a.Equals(b),'|',a=b,'|',a.GetHashCode=b.GetHashCode);
end.

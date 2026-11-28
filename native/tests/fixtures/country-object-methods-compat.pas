program CountryObjectMethodsCompatibility;
uses Countries,System,System.Collections.Generic;
begin
 var first:=new Country('A','B',17,'C');
 var alias:=first;
 var sameFields:=new Country('A','B',17,'C');
 Writeln(first.Equals(alias),'|',first.Equals(sameFields),'|',first.Equals(nil));
 Writeln(first.Equals(Object(alias)),'|',first.Equals(17),'|',first.Equals('A'),'|',first.Equals(new Object));
 Writeln(first.GetHashCode=alias.GetHashCode,'|',first.GetHashCode=first.GetHashCode);
 Writeln(EqualityComparer&<Country>.Default.GetHashCode(first)=first.GetHashCode);
 Writeln(EqualityComparer&<Object>.Default.GetHashCode(Object(first))=first.GetHashCode);
 var setValue:=new HashSet<Country>;
 Writeln(setValue.Add(first),'|',setValue.Add(alias),'|',setValue.Add(sameFields),'|',setValue.Count);
 var objects:=new HashSet<Object>;
 Writeln(objects.Add(first),'|',objects.Add(alias),'|',objects.Add(sameFields),'|',objects.Count);
 var values:=new Dictionary<Country,integer>;values[first]:=7;
 Writeln(values.ContainsKey(alias),'|',values.ContainsKey(sameFields),'|',values[alias]);
 var other:=new Country(nil,nil,0,nil);Writeln(other.Equals(new Country(nil,nil,0,nil)));
end.

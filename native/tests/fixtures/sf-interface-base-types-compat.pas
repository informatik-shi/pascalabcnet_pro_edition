uses System.Collections.Generic,System.Linq;
type
  IRoot=interface end;
  IChild=interface(IRoot) end;
procedure Inspect(labelText:string; kind:System.Type);
begin
  Writeln(labelText,'|',kind.IsInterface,'|',kind.IsClass,'|',kind.BaseType=nil);
end;
begin
  Inspect('sequence',typeof(IEnumerable<integer>));
  Inspect('cursor',typeof(IEnumerator<string>));
  Inspect('collection',typeof(ICollection<real>));
  Inspect('list',typeof(IList<integer>));
  Inspect('dictionary',typeof(IDictionary<string,integer>));
  Inspect('set',typeof(ISet<integer>));
  Inspect('comparable',typeof(System.IComparable<integer>));
  Inspect('equatable',typeof(System.IEquatable<string>));
  Inspect('comparer',typeof(IComparer<integer>));
  Inspect('equality',typeof(IEqualityComparer<string>));
  Inspect('nongeneric',typeof(System.IComparable));
  Inspect('group',typeof(IGrouping<integer,string>));
  Inspect('root',typeof(IRoot));Inspect('child',typeof(IChild));
end.

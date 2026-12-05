uses SF,System.Linq;
procedure Inspect(labelText:string; kind:System.Type);
begin
  var parent:=kind.BaseType;
  Write(labelText,'|',parent=nil,'|');
  if parent<>nil then Writeln(parent.FullName,'|',parent=typeof(Object),'|',parent.BaseType=nil)
  else Writeln('none');
end;
begin
  var groups:=Arr('aa','BB','ccc').GrBy(value->value.Length);
  Inspect('query',groups.GetType);
  var entry:=groups.First;Inspect('group',entry.GetType);
  var outer:=groups.GetEnumerator;Inspect('outer',outer.GetType);
  var elements:System.Collections.Generic.IEnumerable<string>:=entry;
  var inner:=elements.GetEnumerator;Inspect('inner',inner.GetType);
  Inspect('contract',typeof(IGrouping<integer,string>));
end.

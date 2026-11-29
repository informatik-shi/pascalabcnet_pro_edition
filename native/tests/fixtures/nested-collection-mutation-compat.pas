program NestedCollectionMutation;
uses Collections;
type Probe=class
 public n:integer;fired:boolean;owner:Collections.Queue<Probe>;
 function ToString:string;override;
 begin
  if (n=1) and not fired then begin fired:=True;var nextValue:=new Probe;nextValue.n:=2;nextValue.owner:=owner;owner.Enqueue(nextValue);end;
  Result:=n.ToString;
 end;
end;
begin
 var inner:=new Collections.Queue<Probe>;var entry:=new Probe;entry.n:=1;entry.owner:=inner;inner.Enqueue(entry);
 var outer:=new DynArray<Collections.Queue<Probe>>;outer.Add(inner);outer.Add(inner);
 Writeln('nested|',outer.ToString);var saved:()->string:=outer.ToString;Writeln('saved|',saved());
 var linked:=new Collections.LinkedList<Collections.Queue<Probe>>;linked.AddLast(inner);linked.AddLast(new Collections.Queue<Probe>);Writeln('last|[',linked.ToString,']');
 var map:=new AssocArray<Collections.Queue<Probe>,Collections.Queue<Probe>>;map[inner]:=inner;Write('map|',map.ToString);
end.

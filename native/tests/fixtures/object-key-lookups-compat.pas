program ObjectKeyLookups;
type E=(A,B);F=(C,D);
begin
  var values:=new Dictionary<Object,string>;values.Add(Object(1),'first');values[Object(1)]:='updated';
  Writeln(values.Count,'|',values[Object(1)]);values.Add(Object(int64(1)),'long');Writeln(values.Count,'|',values[Object(int64(1))]);
  values.Add(Object(E.A),'enum');Writeln(values.ContainsKey(Object(E.A)),'|',values[Object(E.A)],'|',values.ContainsKey(Object(F.C)));
  values.Add(Object('text'),'string');Writeln(values[Object('text')]);
  var pairObjects:=Seq&<Object>((1,'value'),(1,'value'),(2,'value'));Writeln(pairObjects.Distinct.Count);
  var primitiveObjects:=Seq&<Object>(1,1,int64(1),int64(1),'text','text');Writeln(primitiveObjects.Distinct.Count);
end.

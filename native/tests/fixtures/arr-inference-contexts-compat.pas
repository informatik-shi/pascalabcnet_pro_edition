program ArrInferenceContexts;
type Holder=class
 public source:=Arr(3,4);
 copied:=Arr(source);
end;
begin

 var value:=new Holder;
 Writeln(value.copied.GetType.GetElementType.Name,'|',value.copied);
 value.copied[0]:=9;Writeln(value.source[0],'|',value.copied[0]);
 var qualified:=PABCSystem.Arr(value.source);Writeln(qualified);
end.

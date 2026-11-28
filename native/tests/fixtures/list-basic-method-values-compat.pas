program ListBasicMethodValuesCompatibility;
type Item=record x:integer;end;
begin
 var values:=new List<integer>;
 var appendValue:integer->():=values.Add;
 var containsValue:integer->boolean:=values.Contains;
 var removeValue:integer->():=values.RemoveAt;
 var clearValue:()->():=values.Clear;
 appendValue(7);appendValue(8);
 Writeln(containsValue(7),'|',containsValue(9));
 removeValue(0);Writeln(values.Count,'|',values[0]);
 clearValue();Writeln(values.Count);
 var records:=new List<Item>;
 var appendRecord:Item->():=records.Add;
 var itemValue:Item;itemValue.x:=17;
 appendRecord(itemValue);itemValue.x:=99;
 Writeln(records[0].x,'|',itemValue.x);
 var inferred:=records.Contains;Writeln(inferred(records[0]));
end.

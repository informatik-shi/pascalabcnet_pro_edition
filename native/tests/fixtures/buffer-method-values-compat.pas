program BufferMethodValuesCompatibility;
uses Collections;
begin
 var values:=new DynArray<integer>;
 var addValue:=values.Add;
 var insertValue:(integer,integer)->():=values.Insert;
 var removeValue:integer->():=values.Remove;
 var findValue:integer->integer:=values.Find;
 var reserveValue:integer->():=values.Reserve;
 var resizeValue:integer->():=values.Resize;
 var valueText:()->string:=values.ToString;
 addValue(7);addValue(9);insertValue(1,8);
 Writeln(values.Count,'|',findValue(8),'|',valueText());
 removeValue(0);reserveValue(20);resizeValue(3);
 Writeln(values.Count,'|',values.Capacity,'|',values[0],'|',values[1],'|',values[2]);
 var setValue:=new SimpleSet<integer>;
 var addSet:integer->():=setValue.Add;
 var removeSet:integer->():=setValue.Remove;
 var containsSet:integer->boolean:=setValue.Contains;
 var setText:()->string:=setValue.ToString;
 addSet(7);addSet(7);addSet(8);Writeln(setText(),'|',containsSet(7));
 removeSet(7);Writeln(setText(),'|',containsSet(7));
 var printValue:()->():=setValue.Print;
 var printlnValue:()->():=setValue.Println;
 printValue();Write('|');printlnValue();
end.

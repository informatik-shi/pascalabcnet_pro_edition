program ArrInferenceSources;
begin
 var a:=Arr(1,2);var copied:=Arr(a);
 Writeln(copied.GetType.GetElementType.Name,'|',copied.Length,'|',copied=a);
 copied[0]:=9;Writeln(a[0],'|',copied[0]);
 var list:=new List<integer>(a);var fromList:=Arr(list);
 Writeln(fromList.GetType.GetElementType.Name,'|',fromList.Length,'|',fromList);
 var sequenceValue:sequence of integer:=a;var fromSequence:=Arr(sequenceValue);
 Writeln(fromSequence.GetType.GetElementType.Name,'|',fromSequence.Length,'|',fromSequence);
 var textValue:='abc';var fromString:=Arr(textValue);
 Writeln(fromString.GetType.GetElementType.Name,'|',fromString.Length,'|',fromString);
end.

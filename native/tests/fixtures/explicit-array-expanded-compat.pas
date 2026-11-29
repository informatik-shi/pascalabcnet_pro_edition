begin
  var emptyValues:=Arr&<integer>();Writeln(emptyValues.Length);
  var values:=Arr&<real>(1,2);Writeln(values.Length,'|',values[0],'|',values[1]);
  var mixed:=PABCSystem.Arr&<Object>(42,'text',nil);
  Writeln(mixed.Length,'|',mixed[0].GetType.Name,'|',mixed[1].GetType.Name,'|',mixed[2]=nil);
end.

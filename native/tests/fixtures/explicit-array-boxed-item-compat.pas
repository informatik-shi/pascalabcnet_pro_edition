begin
  var numbers:=new integer[2](1,2);
  var values:=Arr&<Object>(Object(numbers));
  Writeln(values.Length,'|',values[0].GetType.FullName);
end.

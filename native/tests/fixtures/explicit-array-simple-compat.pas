begin
  var values:=Arr&<integer>(1,2);
  Writeln(values.Length,'|',values[0],'|',values[1]);
  var copied:=Arr&<integer>(values);copied[0]:=9;
  Writeln(values[0],'|',copied[0],'|',values=copied);
end.

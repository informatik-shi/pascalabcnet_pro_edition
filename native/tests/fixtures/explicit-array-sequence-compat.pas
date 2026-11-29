begin
  var stream:sequence of integer:=Seq(4,5,6);
  var values:=Arr&<integer>(stream);Writeln(values.Length,'|',values[0],'|',values[2]);
  var letters:=Arr&<char>('ab');Writeln(letters.Length,'|',letters[0],'|',letters[1]);
end.

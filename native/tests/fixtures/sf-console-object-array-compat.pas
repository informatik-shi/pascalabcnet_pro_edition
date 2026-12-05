begin
  var values:=Arr(Object(1),Object('xy'));PrintDelimDefault:='|';
  Write('write:');Write(values);Writeln;
  Write('writeln:');Writeln(values);
  Write('print:');Print(values);Writeln;
  Write('println:');Println(values);
  Writeln('boxed:',Object(values));Writeln('mixed:',values,':end');
  var words:=Arr('aa','bb');Writeln(words);Println(words);
  var empty:=new Object[0];Write('empty:');Write(empty);Writeln(empty);Print(empty);Println(empty);
end.
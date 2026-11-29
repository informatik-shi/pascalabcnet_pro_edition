begin
  var words:=new string[2]('aa','bb');
  var boxedWords:=Arr&<Object>(words);words[0]:='changed';
  Writeln(boxedWords.Length,'|',boxedWords[0],'|',boxedWords[1]);
end.

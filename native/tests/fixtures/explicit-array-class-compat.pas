type
  BaseItem=class public n:integer;end;
  ChildItem=class(BaseItem) end;
begin
  var item:=new ChildItem;item.n:=3;
  var source:=new ChildItem[1](item);var copied:=Arr&<BaseItem>(source);
  Writeln(copied.Length,'|',copied[0]=item);copied[0].n:=9;Writeln(item.n);
  var words:=new string[1];var boxedWords:=Arr&<Object>(words);
  Writeln(boxedWords.Length,'|',boxedWords[0]=nil);
end.

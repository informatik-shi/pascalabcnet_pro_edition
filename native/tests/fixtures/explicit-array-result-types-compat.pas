program ExplicitArrayResultTypesCompatibility;
type BaseItem=class end;ChildItem=class(BaseItem) end;
begin
  var numbers:=Arr&<real>(1,2);Writeln(numbers.GetType.FullName);
  var words:=new string[2]('one','two');var objects:=Arr&<Object>(words);Writeln(objects.GetType.FullName);
  var items:=new ChildItem[1](new ChildItem);var bases:=Arr&<BaseItem>(items);Writeln(bases.GetType.Name);
end.

program ExplicitSequences;
begin
  Writeln(Seq&<integer>().Count);
  Writeln(Seq&<integer>(1,2,3).JoinToString(','));
  var numbers:=Arr(1,2,3);var values:=PABCSystem.Seq&<integer>(numbers);numbers[0]:=99;
  Writeln(values.JoinToString(','),'|',numbers[0]);
  var words:=Arr('first','second');var boxed:=Seq&<Object>(words);words[0]:='changed';
  Writeln(boxed.Count,'|',boxed.First.GetType.Name,'|',words[0]);
  Writeln(Seq&<Object>('hello').Count,'|',Seq&<Object>('hello').First);
  var inner:=Arr(4,5);var nested:=Seq&<array of integer>(inner);inner[0]:=44;
  Writeln(nested.Count,'|',nested.First[0]);
  var objects:=Seq&<Object>(Object(Arr(8,9)));Writeln(objects.Count,'|',objects.First.GetType.Name);
  WriteElements('explicit-sequence-empty.bin',Seq&<integer>());
  var data:=OpenFileInteger('explicit-sequence-empty.bin');Writeln(FileSize(data));data.Close;
end.

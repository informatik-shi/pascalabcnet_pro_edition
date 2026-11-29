program NativeObjectPayloads;
type IntList=List<integer>;PairType=(integer,string);Builder=System.Text.StringBuilder;
begin
  var list:=new IntList(Arr(1,2));var first:Object:=list;var second:Object:=list;
  Writeln(first.GetType.Name,'|',first.ToString,'|',first=second);
  var restored:=IntList(first);restored.Add(3);Writeln(list.JoinToString(','),'|',restored=list);
  var missing:IntList:=nil;var boxedMissing:Object:=missing;Writeln(boxedMissing=nil);
  var missingBack:=IntList(boxedMissing);Writeln(missingBack=nil);
  var currentBuilder:=new Builder('one');var boxedBuilder:Object:=currentBuilder;Builder(boxedBuilder).Append('two');
  Writeln(currentBuilder.ToString,'|',boxedBuilder.ToString,'|',boxedBuilder.GetType.Name);
  var pair:PairType:=(7,'text');var boxedPair:Object:=pair;Writeln(boxedPair.ToString,'|',PairType(boxedPair)=pair);
  Writeln(Seq&<Object>(list,currentBuilder,pair).JoinToString('|'));
end.

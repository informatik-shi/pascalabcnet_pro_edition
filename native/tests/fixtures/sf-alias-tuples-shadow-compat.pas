program SFAliasTupleShadowReference;
uses SF;
type int=string;Pair=(int,bool);Choice=(FunI,Other);
begin
  var values:Pair:=('hi',True);Writeln(values.Item1,'|',values.Item2);
  var selected:=Choice.Other;Writeln(Ord(selected));
end.
program SFAliasTupleReference;
uses SF;
type Pair=(int,bool);Callables=(FunII,PredI);BigPair=(bi,string);
begin
  var values:Pair:=(7,True);Writeln(values.Item1,'|',values.Item2);
  var first:FunII:=x->x+1;var second:PredI:=x->x>0;var callbacks:Callables:=(first,second);Writeln(callbacks.Item1(3),'|',callbacks.Item2(-1));
  var large:bi:=123;var big:BigPair:=(large,'hi');Writeln(big.Item1,'|',big.Item2);
end.
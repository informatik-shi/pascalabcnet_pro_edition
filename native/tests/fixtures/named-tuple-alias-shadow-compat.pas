uses System;
type Tuple=integer;SingleTuple=System.Tuple<integer>;Pair=Tuple<integer,string>;
begin var value:=new SingleTuple(7);Writeln(value.Item1,'|',value.GetType.Name);var pairValue:=new Pair(1,'text');Writeln(pairValue.Item2,'|',pairValue.GetType.Name);end.

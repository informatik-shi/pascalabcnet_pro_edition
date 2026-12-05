program SFTypesReference;
uses SF,System,System.Collections.Generic;
function AddOne(value:integer):integer:=value+1;
function Positive(value:integer):boolean:=value>0;
procedure Mark;begin Write('A');end;
procedure Show(value:integer);begin Write(value);end;
begin
 var count:SF.int:=3;var test:SF.bool:=True;var number:SF.bi:=BigInteger.Parse('12345678901234567890');
 var add:SF.FunII:=AddOne;var predicateValue:SF.PredI:=Positive;var action:SF.Act:=Mark;var printValue:SF.ProcI:=Show;
 Writeln(count,'|',test,'|',number,'|',add(4),'|',predicateValue(2));action();printValue(7);Writeln;
 var keys:=new SF.HS<integer>;Writeln(keys.Add(1),'|',keys.Add(1),'|',keys.Count);
 var first:SF.FunI:=SF.RI;var second:SF.FunI:=SF.RI;var standard:SF.FunI:=ReadInteger;var equal:=EqualityComparer&<SF.FunI>.Default;
 Writeln(equal.Equals(first,second),'|',equal.Equals(first,standard));
end.

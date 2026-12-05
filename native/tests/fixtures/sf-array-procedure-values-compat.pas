program SFArrayProcedureValuesReference;
uses SF,System.Collections.Generic;
type Integers=array of integer;
Transform=integer->integer;
ReverseAction=procedure(a:Integers);
TransformAction=procedure(a:Integers;f:Transform);
begin
  var a:=Arr(1,2,3);var reverseFirst:ReverseAction:=SF.Rev&<integer>;var reverseSecond:ReverseAction:=SF.Rev&<integer>;var transformActionValue:TransformAction:=SF.Tr&<integer>;
  reverseFirst(a);transformActionValue(a,x->x+10);Writeln(a.JtS(','));
  Writeln(reverseFirst=reverseSecond,'|',EqualityComparer&<ReverseAction>.Default.Equals(reverseFirst,reverseSecond));
  var empty:=new integer[0];reverseFirst(empty);transformActionValue(empty,x->x);Writeln(empty.Length);
end.
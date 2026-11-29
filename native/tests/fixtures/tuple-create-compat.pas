uses System;
type One=Tuple<integer>;
Pair=Tuple<integer,string>;
Fn=()->integer;

ValueRecord=record n:integer;end;function Step:integer;begin Result:=42;end;
function Next(value:integer):integer;begin Write(value);Result:=value;end;
procedure Shadow;
begin var Tuple:integer:=3;Writeln('shadow|',System.Tuple.Create(Tuple).Item1);end;
begin
var v1:=Tuple.Create(1);Writeln('1|',v1.GetType.Name,'|',v1.Item1);
var v2:=Tuple.Create(1,'text');Writeln('2|',v2.GetType.Name,'|',v2.Item1);
var v3:=Tuple.Create(1,2,3);Writeln('3|',v3.GetType.Name,'|',v3.Item1);
var v4:=Tuple.Create(1,2,3,4);Writeln('4|',v4.GetType.Name,'|',v4.Item1);
var v5:=Tuple.Create(1,2,3,4,5);Writeln('5|',v5.GetType.Name,'|',v5.Item1);
var v6:=Tuple.Create(1,2,3,4,5,6);Writeln('6|',v6.GetType.Name,'|',v6.Item1);
var v7:=Tuple.Create(1,2,3,4,5,6,7);Writeln('7|',v7.GetType.Name,'|',v7.Item1);var number:integer:=-1;var byteValue:=System.Tuple.Create&<byte>(number);Writeln('byte|',byteValue.Item1);
var first:integer->One:=Tuple.Create&<integer>;var another:integer->One:=Tuple.Create&<integer>;Writeln('saved-one|',first(9).Item1,'|',first=another);
var second:(integer,string)->Pair:=System.Tuple.Create&<integer,string>;Writeln('saved-pair|',second(1,'text').Item2);
var erased:integer->Object:=Tuple.Create&<integer>;Writeln('object-result|',erased(4).GetType.Name);
var raw:=Tuple.Create&<integer>;Writeln('inferred-function|',raw(8).Item1);
var nilValue:=Tuple.Create&<Object>(nil);Writeln('nil|',nilValue.ToString,'|',nilValue.GetHashCode);
var nestedValue:=Tuple.Create(Tuple.Create(1),Tuple.Create(2,'text'));Writeln('nested|',nestedValue.Item1.Item1,'|',nestedValue.Item2.Item2);
var original:ValueRecord;original.n:=7;var copied:=Tuple.Create(original);original.n:=9;Writeln('record|',copied.Item1.n);
var callback:Fn:=Step;var callableValue:=Tuple.Create(callback);var savedCallback:=callableValue.Item1;Writeln('callable|',savedCallback());
var ordered:=Tuple.Create(Next(1),Next(2));Writeln('|',ordered.Item1,'|',ordered.Item2);
Shadow;
end.
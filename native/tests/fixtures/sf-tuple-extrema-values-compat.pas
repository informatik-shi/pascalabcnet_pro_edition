program SFTupleExtremaReference;
uses SF,System;
begin
  var a:=(3,1);var b:=(3,1,2);var c:=(4,2,1,3);var d:=(5,2,4,1,3);
  Writeln(a.Min,'|',a.Max);Writeln(b.Min,'|',b.Max);Writeln(c.Min,'|',c.Max);Writeln(d.Min,'|',d.Max);
  var text:=('b','a','c');Writeln(text.Min,'|',text.Max);
  var n:=Double.NaN;var reals:=(1.0,n,2.0);Writeln(reals.Min,'|',reals.Max);
  var singleValues:=(single(1),single(n));Writeln(singleValues.Min,'|',singleValues.Max);
  var textValue:string:='a';var missing:string;var nullLast:=(textValue,missing);
  Writeln(nullLast.Min,'|',nullLast.Max);
end.
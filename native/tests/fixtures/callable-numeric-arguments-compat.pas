program CallableNumericArguments;
uses System;
var calls:integer;
function Source:int64;begin calls+=1;Result:=4294967295;end;
begin
 var byteEcho:byte->byte:=n->n;var shortEcho:smallint->smallint:=n->n;
 var intEcho:integer->integer:=n->n;var unsignedEcho:uint64->uint64:=n->n;var wideEcho:int64->int64:=n->n;
 var negative:integer:=-1;var overflow:=65537;var wide:int64:=4294967297;var signed:int64:=-1;var maximum:uint64:=18446744073709551615;
 Writeln(byteEcho(negative),'|',shortEcho(overflow),'|',intEcho(wide));
 Writeln(unsignedEcho(signed),'|',wideEcho(maximum));
 var smallEcho:single->single:=n->n;Writeln(smallEcho(Double.MaxValue).ToString('R'));
 Writeln(byteEcho(-1),'|',shortEcho(65537));
 var argument:()->int64:=Source;Writeln(byteEcho(argument),'|',calls);
 Writeln(unsignedEcho(negative),'|',unsignedEcho(shortint(-1)),'|',unsignedEcho(smallint(-1)));
 Writeln(unsignedEcho(-1));
end.
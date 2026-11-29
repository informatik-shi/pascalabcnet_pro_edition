program FactoryNumericArguments;
uses System;
var calls:integer;
function Value:int64;begin calls+=1;Result:=4294967295;end;
begin
 var negative:integer:=-1;var wide:int64:=65537;var maximum:uint64:=18446744073709551615;
 Writeln(Arr&<byte>(negative,256,257).JoinToString('|'));
 Writeln(Seq&<smallint>(wide,65535).JoinToString('|'));
 Writeln(Arr&<int64>(maximum).JoinToString('|'));
 Writeln(Seq&<uint64>(negative).JoinToString('|'));
 var callback:()->int64:=Value;Writeln(Arr&<byte>(callback).JoinToString('|'),'|',calls);
 Writeln(Seq&<byte>(callback).JoinToString('|'),'|',calls);
 Writeln(Arr&<uint64>(-1).JoinToString('|'),'|',Seq&<uint64>(-1).JoinToString('|'));
end.
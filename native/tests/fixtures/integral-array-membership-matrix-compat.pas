program IntegralArrayMembership;
var a_shortint:array of shortint;
var a_byte:array of byte;
var a_smallint:array of smallint;
var a_word:array of word;
var a_integer:array of integer;
var a_longword:array of longword;
var a_int64:array of int64;
var a_uint64:array of uint64;
function Missing:array of byte;begin Write('A');Result:=nil;end;
function Query:int64;begin Write('X');Result:=-1;end;
begin
 a_shortint:=Arr(shortint.MinValue,shortint(0),shortint(1),shortint.MaxValue);
 a_byte:=Arr(byte.MinValue,byte(0),byte(1),byte.MaxValue);
 a_smallint:=Arr(smallint.MinValue,smallint(0),smallint(1),smallint.MaxValue);
 a_word:=Arr(word.MinValue,word(0),word(1),word.MaxValue);
 a_integer:=Arr(integer.MinValue,integer(0),integer(1),integer.MaxValue);
 a_longword:=Arr(longword.MinValue,longword(0),longword(1),longword.MaxValue);
 a_int64:=Arr(int64.MinValue,int64(0),int64(1),int64.MaxValue);
 a_uint64:=Arr(uint64.MinValue,uint64(0),uint64(1),uint64.MaxValue);
 foreach var current in Arr(shortint.MinValue,shortint(0),shortint(1),shortint.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(byte.MinValue,byte(0),byte(1),byte.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(smallint.MinValue,smallint(0),smallint(1),smallint.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(word.MinValue,word(0),word(1),word.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(integer.MinValue,integer(0),integer(1),integer.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(longword.MinValue,longword(0),longword(1),longword.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 foreach var current in Arr(int64.MinValue,int64(0),int64(1),int64.MaxValue) do
 Writeln(current in a_shortint,'|',current in a_byte,'|',current in a_smallint,'|',current in a_word,'|',current in a_integer,'|',current in a_longword,'|',current in a_int64,'|',current in a_uint64);
 Writeln(Query in Missing);
 var absent:array of byte:=nil;Writeln(int64(256) in absent);
end.

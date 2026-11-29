program ScalarCompareWidths;
begin
  var b:byte:=255;var fb:byte->integer:=b.CompareTo;b:=0;Writeln(fb(0));
  var sb:shortint:=-128;var fsb:shortint->integer:=sb.CompareTo;sb:=0;Writeln(fsb(127));
  var w:word:=65535;var fw:word->integer:=w.CompareTo;w:=0;Writeln(fw(0));
  var sw:smallint:=-32768;var fsw:smallint->integer:=sw.CompareTo;sw:=0;Writeln(fsw(32767));
  var u:longword:=4294967295;var fu:longword->integer:=u.CompareTo;u:=0;Writeln(fu(0));
  var wide:uint64:=18446744073709551615;var fwide:uint64->integer:=wide.CompareTo;wide:=0;Writeln(fwide(0));
  var signed:int64:=-9223372036854775808;var fsigned:int64->integer:=signed.CompareTo;signed:=0;Writeln(fsigned(0));
  var ch:char:='Z';var fch:char->integer:=ch.CompareTo;ch:='A';Writeln(fch('A'));
  var realValue:=StrToReal('NaN');var fr:real->integer:=realValue.CompareTo;realValue:=0;Writeln(fr(StrToReal('NaN')),'|',fr(0));
  var singleValue:=single.Parse('NaN');var fSingle:single->integer:=singleValue.CompareTo;singleValue:=0;Writeln(fSingle(single.Parse('NaN')),'|',fSingle(0));
end.
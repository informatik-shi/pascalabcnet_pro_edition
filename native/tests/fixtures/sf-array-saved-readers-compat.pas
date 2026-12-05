program SFArraySavedReadersReference;
uses SF,System.Collections.Generic;
type PairReader = () -> (integer,integer);
     ArrayReader = integer -> array of integer;
begin
  var a:=SF.RAI(3);Readln;Writeln(a);
  var b:=RAR(2);Readln;Writeln(b);
  Writeln(RAI(0).Length,'|',RAR(0).Length);
  var pair:PairReader:=SF.RI2;Writeln(pair());Readln;
  var first:ArrayReader:=SF.RAI;var second:ArrayReader:=RAI;
  var equal:=EqualityComparer&<ArrayReader>.Default;
  Writeln(equal.Equals(first,second));
  Writeln(first(2));Readln;
  var again:PairReader:=SF.RI2;var standard:PairReader:=ReadInteger2;
  var pairs:=EqualityComparer&<PairReader>.Default;
  Writeln(pairs.Equals(pair,again),'|',pairs.Equals(pair,standard));
end.
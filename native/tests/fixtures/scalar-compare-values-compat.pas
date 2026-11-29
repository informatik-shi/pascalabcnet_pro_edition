program ScalarComparisonValues;
begin
  var number:=12;var compareInteger:integer->integer:=number.CompareTo;number:=99;Writeln(compareInteger(12),'|',compareInteger(11),'|',compareInteger(13));
  var big:=128bi;var compareBig:BigInteger->integer:=big.CompareTo;big:=0;Writeln(compareBig(127bi),'|',compareBig(128bi));
  var truth:=true;var compareBool:boolean->integer:=truth.CompareTo;truth:=false;Writeln(compareBool(false));
  var letter:char:='B';var compareChar:char->integer:=letter.CompareTo;letter:='Z';Writeln(compareChar('A'),'|',compareChar('B'),'|',compareChar('C'));
end.

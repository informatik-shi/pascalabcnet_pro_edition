program SFPrintSequenceReference;
uses SF;
function MapValue(x:integer):string:='v'+x;
begin
  var a:=Arr(1,2);var same:=a.Pr;Writeln('|');a[0]:=7;Writeln(same.JtS(','));
  var line:=a.Prln;Writeln(line.JtS(','));
  var chars:=Seq('a','b');var sameChars:=chars.Pr;Writeln('|');var lineChars:=chars.Prln;Writeln(lineChars.JtS(''));
  a.PL;a.PL(MapValue);
  var list:=new List<integer>(Arr(3,4));var listSequence:=list.Pr;Writeln('|',listSequence.JtS(','));
  var fixedValues:array[2..3] of integer:=(5,6);var fixedSequence:=fixedValues.Pr;Writeln('|');fixedValues[2]:=8;Writeln(fixedSequence.JtS(','));
  var empty:=new integer[0];var emptySequence:=empty.Prln;Writeln(emptySequence.Count);empty.PL;
  var integerMatrix:=MatrByRow(2,2,Seq(1,2,3,4));var sameMatrix:=integerMatrix.Pr;Writeln(integerMatrix=sameMatrix);
  integerMatrix.Pr(2);var realMatrix:=MatrByRow(1,2,Seq(1.5,2.25));realMatrix.Pr;
end.
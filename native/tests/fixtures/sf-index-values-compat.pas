program SFIndexValuesReference;
uses SF;
begin
  var values:=Arr(5,2,7,2);Writeln(values.IMin,'|',values.IMax,'|',values.IndexMin(2),'|',values.IndexMax(3));
  var ties:=Arr(2,2,2);Writeln(ties.IndexMin,'|',ties.IndexMax(1));
  var realValues:=Arr(Double.NaN,1.0,-1.0);Writeln(realValues.IMin,'|',realValues.IMax);
  var words:=Arr('bb','aa','cc');Writeln(words.IMin,'|',words.IMax);
  var singleMissing:=new string[1];Writeln(singleMissing.IMin,'|',singleMissing.IMax);
  var firstMissing:=new string[2];firstMissing[1]:='abc';Writeln(firstMissing.IMin,'|',firstMissing.IMax);
  var lastMissing:=new string[2];lastMissing[0]:='abc';Writeln(lastMissing.IMin,'|',lastMissing.IMax);
end.
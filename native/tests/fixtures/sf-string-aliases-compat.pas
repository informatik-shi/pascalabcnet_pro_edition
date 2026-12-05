program SFStringAliasesReference;
uses SF;
begin
  var words:=' one  two'+#9+'three ';
  Writeln(words.ToW);
  var integerText:=' -12 ';var realText:='1.25';
  Writeln(integerText.ToI,'|',realText.ToR);
  var integers:='1 -2 3';var reals:='1.5 -2.25 3';
  Writeln(integers.ToIs);Writeln(reals.ToRs);
  Writeln(words.Len,'|',Arr(7,8,9).Len);
  var empty:='';Writeln(empty.ToW.Length,'|',empty.ToIs.Length,'|',empty.ToRs.Length);
  var small:string[8]:='12';Writeln(small.ToI);
end.
program SFSequenceConversionsReference;
uses SF;
begin
  var values:=Arr(3,1,3,2);var copy:=values.ToA;copy[0]:=99;Writeln(values,'|',copy);
  var listValue:=values.ToL;listValue.Add(5);Writeln(listValue);
  Writeln(values.ToHS.Count,'|',values.ToSS.ToArray);
  Writeln(values.Dst.ToArray);
  var lazy:=Range(1,5).Where(x->x mod 2=1);Writeln(lazy.ToA,'|',lazy.ToL);
end.
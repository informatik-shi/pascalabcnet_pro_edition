program SFFixedSequenceViewsReference;
uses SF;
begin
  var values:array[-2..0] of integer;values[-2]:=7;values[-1]:=3;values[0]:=7;
  var copy:=values.ToA;copy[0]:=99;Writeln(values[-2],'|',copy);
  Writeln(values.JtS(','),'|',values.Str,'|',values.ToS('/'));
  Writeln(values.ToL,'|',values.ToHS.Count,'|',values.ToSS.ToArray);
  var distinct:=values.Dst;values[-2]:=8;Writeln(distinct.ToArray);
end.
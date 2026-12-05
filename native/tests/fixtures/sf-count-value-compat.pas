program SFCountValueReference;
uses SF,System;
begin
  var a:=Arr(1,2,2,3);Writeln(a.Cnt(2),'|',a.CountOf(2));
  var d:=Arr(real.NaN,1.0,real.NaN);Writeln(d.Cnt(real.NaN));
  var s:array of string:=('aa',nil,'aa',nil);Writeln(s.Cnt('aa'));
  var l:=new List<integer>(a);Writeln(l.Cnt(2));
end.
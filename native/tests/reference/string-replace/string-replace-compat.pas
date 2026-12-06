uses GraphWPF;
begin
  var s:='aaab';Writeln(s.Replace('aa','x'));
  Writeln('aaaa'.Replace('aa','b'));
  Writeln('aaaaa'.Replace('aaa','b'));
  Writeln('abc'.Replace('z','X'));
  Writeln('abc'.Replace('b',''));
  Writeln('abc'.Replace('b',nil));
  Writeln('abababa'.Replace('aba','X'));
  Writeln('aAaa'.Replace('a','b'));
  Writeln('aba'.Replace('a','a'));
  var empty:='';Writeln('[',empty.Replace('ab','c'),']');
  Writeln('abc'.Replace('b','XY'));
  Writeln('abc'.Replace('bc','X'));
Window.Close;
end.

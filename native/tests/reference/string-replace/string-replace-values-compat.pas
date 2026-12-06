uses GraphWPF;
begin
  var s:='aaab';
  var text:(string,string)->string:=s.Replace;var chars:(char,char)->string:=s.Replace;
  s:='new';Writeln(text('aa','x'),'|',chars('a','X'),'|',s);
  var inferred:=s.Replace;Writeln(inferred('n','N'));
  var exact:(char,char)->string:=s.Replace;Writeln(inferred.Equals(exact));
  var first:(string,string)->string:=s.Replace;var copied:=first;
  Writeln(first.Equals(copied),'|',first=copied);
Window.Close;
end.

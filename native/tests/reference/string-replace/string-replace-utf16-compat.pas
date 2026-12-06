uses GraphWPF;
procedure Codes(s:string);
begin
  Write(s.Length);
  foreach var c in s do Write('|',Ord(c));
  Writeln;
end;
begin
  var s:='a'+#0+'a';Codes(s.Replace(#0,'X'));
  s:=#55357#56832+#55357#56832;Codes(s.Replace(#55357,'A'));
  Codes(s.Replace(#55357#56832,'Z'));
  s:=#1072#1040#1072;Codes(s.Replace(#1072,#1073));
Window.Close;
end.

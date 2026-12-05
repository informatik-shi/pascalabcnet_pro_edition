program SFTuplePrintReference;
uses SF;
begin
  var a:=(1,'hi');var b:=(1,'hi',True);var c:=(1,'hi',True,2.5);var d:=(1,'hi',True,2.5,7);
  var x2:=a.Pr;Writeln('|',x2.Item2);var x3:=b.Pr;Writeln('|',x3.Item3);var x4:=c.Pr;Writeln('|',x4.Item4);var x5:=d.Pr;Writeln('|',x5.Item5);
  x2:=a.Prln;x3:=b.Prln;x4:=c.Prln;x5:=d.Prln;
  var missing:(integer,string);Writeln(missing.Pr=nil);Writeln(missing.Prln=nil);
end.
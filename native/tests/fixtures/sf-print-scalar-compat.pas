program SFPrintScalarReference;
uses SF;
begin
  var i:=2;var wide:=int64(3);var r:=1.5;var big:=BigInteger(4);var c:='x';var yes:=True;var text:='hi';
  var i2:=i.Pr;var w2:=wide.Pr;var r2:=r.Pr;var b2:=big.Pr;var c2:=c.Pr;var y2:=yes.Pr;var t2:=text.Pr;Writeln('|');
  Writeln(i2,'|',w2,'|',r2,'|',b2,'|',c2,'|',y2,'|',t2);
  i2:=i.Prln;w2:=wide.Prln;r2:=r.Prln;b2:=big.Prln;c2:=c.Prln;y2:=yes.Prln;t2:=text.Prln;

  var empty:string:=nil;Writeln(empty.Pr=nil);Writeln(empty.Prln=nil);
end.
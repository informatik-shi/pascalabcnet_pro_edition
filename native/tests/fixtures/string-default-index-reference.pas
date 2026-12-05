program StringDefaultIndexReference;
uses SF,System;
begin
  var words:=new string[2];Writeln(words[1]=nil);words[0]:='a';Writeln(words.IMin,'|',words.IndexMin);words[1]:=nil;
  try Writeln('short:',words.IMin);except on e:Exception do Writeln('short:',e.GetType.Name);end;
  try Writeln('direct:',words.IndexMin);except on e:Exception do Writeln('direct:',e.GetType.Name);end;
end.
uses SF,System.Collections.Generic;
type Callback=()->();
begin
  Write('before|');SF.__InitModule__;SF.__FinalizeModule__;__InitModule__;__FinalizeModule__;Writeln('after');
  var first:()->():=SF.__InitModule__;var again:()->():=SF.__InitModule__;
  var last:()->():=SF.__FinalizeModule__;var lastAgain:()->():=SF.__FinalizeModule__;
  Writeln(first=again,'|',last=lastAgain,'|',first=last);first;last;
  var unqualified:()->():=__InitModule__;var unqualifiedLast:()->():=__FinalizeModule__;Writeln(first=unqualified,'|',last=unqualifiedLast);
  Writeln(EqualityComparer&<Callback>.Default.Equals(first,again),'|',EqualityComparer&<Callback>.Default.Equals(first,unqualified),'|',EqualityComparer&<Callback>.Default.Equals(first,last));
  var copied:=first;Writeln(first=copied,'|',first=nil);
  Writeln('done');
end.

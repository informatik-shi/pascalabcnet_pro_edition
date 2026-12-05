program SFObjectArrayBoxesReference;
uses SF,System.Collections.Generic;
type ObjectArray=array of Object;
begin
  var values:=Arr(Object(1),Object('x'));var boxed:Object:=values;var again:Object:=values;
  Writeln(boxed.GetType.Name,'|',boxed.GetType.IsArray,'|',boxed.Equals(again));
  var restored:=ObjectArray(boxed);restored[0]:=Object(7);Pr(Object(values));Writeln('|');
  var other:=Arr(Object(7),Object('x'));var seen:=new HashSet<Object>;seen.Add(boxed);Writeln(seen.Contains(Object(values)),'|',seen.Contains(Object(other)));
  var missing:ObjectArray;var boxedNil:Object:=missing;Writeln(boxedNil=nil);
end.
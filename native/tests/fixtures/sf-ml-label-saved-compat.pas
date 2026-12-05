uses MLUtilsABC,System.Collections.Generic;
type Strings=array of string;Ints=array of integer;
Encode=function(labels:Strings;var classes:Strings):Ints;
One=Strings->Ints;
function EncodeLabels(value:integer):integer:=value+10;
begin
  var action:Encode:=MLUtilsABC.EncodeLabels;var again:Encode:=MLUtilsABC.EncodeLabels;var classes:Strings;
  Writeln(action(Arr('bb','aa','bb'),classes),'|',classes);
  Writeln(action=again,'|',EqualityComparer&<Encode>.Default.Equals(action,again));
  var plain:One:=MLUtilsABC.EncodeLabels;Writeln(plain(Arr('aa','bb','aa')));
  var transform:(Strings,Strings)->Ints:=MLUtilsABC.TransformLabels;Writeln(transform(Arr('aa','bb'),Arr('bb','aa')));
  var decode:(Ints,Strings)->Strings:=MLUtilsABC.DecodeLabels;Writeln(decode(Arr(1,0),classes));
  var unique:Strings->Strings:=UniqueLabels;Writeln(unique(Arr('AA','aa','AA')));
  Writeln(EncodeLabels(2));
end.

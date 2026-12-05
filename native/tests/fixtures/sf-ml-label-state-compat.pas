uses MLUtilsABC;
begin
  var labels:=Arr('bb','aa','bb');var old:=labels;
  Writeln(EncodeLabels(labels,labels),'|',labels,'|',old);
  var empty:=new string[0];var classes:=Arr('old');var before:=classes;
  Writeln(EncodeLabels(empty,classes).Length,'|',classes.Length,'|',before);
  var missing:string:=nil;Writeln(UniqueLabels(Arr(missing,'aa',missing,'AA','aa')));
  Writeln(TransformLabels(Arr('aa','AA','ёж','ЁЖ'),Arr('AA','aa','ЁЖ','ёж')));
  Writeln(DecodeLabels(Arr(1,0,1),Arr('aa',missing)));
  var first:=UniqueLabels(empty);var second:=UniqueLabels(empty);Writeln(Object(first)=Object(second));
end.

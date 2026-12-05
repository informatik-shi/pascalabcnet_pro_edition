uses MLUtilsABC;
begin
  var classes:array of string;var encoded:=EncodeLabels(Arr('bb','aa','bb','CC'),classes);Writeln(encoded,'|',classes);
  Writeln(EncodeLabels(Arr('aa','bb','aa')));
  var numbers:array of integer;Writeln(EncodeLabelsInt(Arr(9,-2,9,0),numbers),'|',numbers);
  Writeln(TransformLabels(Arr('bb','aa'),Arr('aa','bb','aa')));
  Writeln(TransformLabelsInt(Arr(9,-2),Arr(9,-2,9)));
  Writeln(DecodeLabels(Arr(2,0,1),classes));
  Writeln(UniqueLabels(Arr('bb','aa','bb','CC')));
end.

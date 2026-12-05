uses SF;
begin
  var values:array[2..3] of integer:=(3,1);var query:=values.Ord;values[2]:=9;Writeln(query.ToArray);
  var plain:=values.Order;values[3]:=8;Writeln(plain.ToArray);
  var words:array[-2..-1] of string:=('aa','BB');Writeln(words.Order.ToArray,'|',words.Ord.ToArray);
end.
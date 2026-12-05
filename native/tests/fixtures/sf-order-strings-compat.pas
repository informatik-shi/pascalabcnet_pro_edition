uses SF;
begin
  var values:=Arr('bb','AA','aa','BB');Writeln(values.Order.ToArray);Writeln(values.Ord.ToArray);
  Writeln(values.Order&<string>().ToArray);Writeln(values.OrderDescending&<string>().ToArray);Writeln(values.OrderDescending.ToArray);Writeln(values.OrdD.ToArray);
  var empty:=new integer[0];Writeln(empty.Ord.ToArray);
  var numbers:=Arr(3,1,2,1);Writeln(numbers.Ord.ToArray,'|',numbers.OrdD.ToArray);
end.
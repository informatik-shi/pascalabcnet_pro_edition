uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(1.23456,-2.0,real.PositiveInfinity));
  values.Print;Writeln('|');values.Println;
  PrintDelimDefault:=';';values.Print;Writeln('|');
  var empty:=new Vector(0);empty.Print;Write('A');empty.Println;Writeln('B');
  var print:()->():=values.Print;var line:()->():=values.Println;print();Writeln('|');line();
end.

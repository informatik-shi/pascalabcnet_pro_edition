uses LinearAlgebraML;
begin
  var values:=new Vector(Arr(3,4));var alias:=values.Data;
  var copy:()->Vector:=values.Normalized;var inplace:()->Vector:=values.Normalize;
  var independent:=copy();independent[0]:=9;Writeln(values,'|',independent);
  Writeln(Object(inplace())=Object(values),'|',alias);
  PrintDelimDefault:='|';var print:()->():=values.Print;print();Writeln;
end.

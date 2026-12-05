program SFCountBoundsEqualityReference;
uses SF;
begin
  var values:=Arr(5,2,7,2);Writeln(values.Cnt,'|',values.H);
  Writeln(values.Eq(Arr(5,2,7,2)),'|',values.Eq(Arr(5,2,7)));
  var empty:=new integer[0];var missing:array of integer;
  Writeln(empty.Cnt,'|',empty.H,'|',missing.H);
  Writeln(missing.Eq(missing),'|',missing.Eq(empty),'|',empty.Eq(missing));
  var nanValues:=Arr(Double.NaN,0.0);Writeln(nanValues.Eq(nanValues),'|',nanValues.Eq(Arr(Double.NaN,-0.0)));
  var fixedValues:array[2..3] of integer;fixedValues[2]:=5;fixedValues[3]:=2;
  Writeln(fixedValues.Cnt);

  var text:='Я😀';Writeln(text.Cnt);
  Writeln(Range(1,5).Where(x->x mod 2=0).Cnt);
end.
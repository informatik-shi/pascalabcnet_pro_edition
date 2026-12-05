program SFPrintLinesValueReference;
uses SF;
begin
  var values:=Arr(1,2);var result:=values.PL;Writeln('created');values[0]:=7;Writeln(result.JtS(','));
  var mapped:=values.PL(x->x*10);Writeln('mapped:',mapped.JtS(','));
end.
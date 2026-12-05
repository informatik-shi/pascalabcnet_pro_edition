begin
  var zero:=0.0;var one:=1.0;var largest:=real.MaxValue;
  Writeln(one/zero,'|',-one/zero,'|',zero/zero);
  Writeln(largest+largest,'|',largest*largest,'|',-largest-largest);
  Writeln(real.NaN+one,'|',real.PositiveInfinity-real.PositiveInfinity,'|',zero*real.PositiveInfinity);
end.

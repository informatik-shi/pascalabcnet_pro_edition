begin
  var large:=1e308;large+=large;Writeln(large);large/=large;Writeln(large);
  var negative:real:=-1e308;negative-=1e308;Writeln(negative);
  var tiny:=1e-300;tiny*=tiny;Writeln(tiny);
  var quotient:=1.0;quotient/=0;Writeln(quotient);
end.

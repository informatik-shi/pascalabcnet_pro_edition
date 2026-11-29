program RoundTripFormatCompatibility;
begin
  foreach var value in new real[8](0.1,1.0/3,1.2345678901234567,1e20,1e-20,1e-300,1.7976931348623157e308,-0.0) do
    Writeln(value.ToString('R'),'|',Format('{0:R3}',value));
  foreach var value in new single[5](0.1,1.2345678,1e20,1e-20,-0.0) do
    Writeln(value.ToString('R'),'|',Format('{0:r9}',value));
end.

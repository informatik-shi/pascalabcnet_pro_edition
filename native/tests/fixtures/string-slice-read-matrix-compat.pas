program StringSliceReadMatrix;
begin
  for var first:=0 to 5 do
    for var last:=-1 to 6 do
      foreach var step in new integer[6](-3,-1,1,2,2147483647,-2147483648) do begin
        var text:='abcdef';
        Writeln('<',text.SystemSlice(0,first+1,last+1,step),'>');
        Writeln('<',text.SystemSlice0(0,first,last,step),'>');
      end;
  foreach var situation in new integer[3](1,2,3) do
    foreach var step in new integer[4](-3,-1,1,2) do begin
      Writeln('<','abcdef'.SystemSlice(situation,3,5,step),'>');
      Writeln('<','abcdef'.SystemSlice0(situation,2,4,step),'>');
    end;
  Writeln('<',''.SystemSlice(3,0,0),'>');
  Writeln('<',''.SystemSlice0(3,0,0,-1),'>');
end.

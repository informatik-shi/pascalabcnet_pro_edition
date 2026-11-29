program SingleCasts;
uses System;
begin
 foreach var value in Arr(Double.NaN,Double.PositiveInfinity,Double.NegativeInfinity,Double.MaxValue,real.Parse('3.4028235e38'),real.Parse('3.4028236e38'),real.Parse('3.4028235677973362e38'),real.Parse('3.4028235677973366e38'),real.Parse('-3.4028235677973362e38'),real.Parse('-3.4028235677973366e38')) do begin
   var small:=single(value);Writeln(small.ToString('R'));
 end;
 Writeln(single(Single.NaN).ToString('R'));
 var initial:single:=1e39;Writeln(initial.ToString('R'));
end.
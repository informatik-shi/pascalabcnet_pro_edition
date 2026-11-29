program StringSliceAssignmentMatrix;
begin
  for var first:=0 to 5 do
    for var last:=-1 to 6 do
      foreach var step in new integer[6](-3,-1,1,2,2147483647,-2147483648) do begin
        var fromValue:=first;var toValue:=last;
        var count:=CheckAndCorrectFromToAndCalcCountForSystemSlice(0,6,fromValue,toValue,step);
        var replacement:=StringOfChar('X',count);var text:='abcdef';
        text.SystemSliceAssignment(replacement,0,first+1,last+1,step);Writeln(text);
        text:='abcdef';text.SystemSliceAssignment0(replacement,0,first,last,step);Writeln(text);
      end;
end.
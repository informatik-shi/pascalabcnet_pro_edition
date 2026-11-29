program StringSliceAssignmentPartial;
begin
  var text:='abcdef';
  try text.SystemSliceAssignment('12345678',4,1,9);except on e:Exception do Writeln(e.GetType.Name,'|',text);end;
end.
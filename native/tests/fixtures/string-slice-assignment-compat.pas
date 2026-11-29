program StringSliceAssignmentCompatibility;
begin
  var text:='abcdef';text.SystemSliceAssignment('XYZ',0,2,5);Writeln(text);
  text:='abcdef';text.SystemSliceAssignment0('XYZ',0,1,4);Writeln(text);
  text:='abcdef';text.SystemSliceAssignment('XYZ',0,1,6,2);Writeln(text);
  text:='abcdef';text.SystemSliceAssignment('XYZ',0,6,1,-2);Writeln(text);
  text:='abcdef';text.SystemSliceAssignment(text,3,0,0);Writeln(text);
end.
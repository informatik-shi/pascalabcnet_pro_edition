program StringSliceAssignmentErrors;
begin
  foreach var mode in new integer[5](0,1,2,3,4) do begin
    var text:string:='abcdef';var rightValue:string:='XYZ';
    if mode=0 then text:=nil;if mode=1 then rightValue:=nil;
    try
      if mode=2 then text.SystemSliceAssignment(rightValue,0,2,5,0)
      else if mode=3 then text.SystemSliceAssignment(rightValue,0,0,5)
      else if mode=4 then text.SystemSliceAssignment('X',0,2,5)
      else text.SystemSliceAssignment(rightValue,0,2,5);
    except on e:Exception do Writeln(mode,'|',e.GetType.Name,'|',text=nil);end;
  end;
end.
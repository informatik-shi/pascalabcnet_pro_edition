uses MLUtilsABC,LinearAlgebraML;
begin
  var data:=Arr(-2,0,3);var vectorValue:=IntsToLabels(data);data[0]:=99;Writeln(vectorValue,'|',LabelsToInts(vectorValue));
  var copyValue:=CloneOrNil(vectorValue);copyValue[0]:=8;Writeln(vectorValue,'|',copyValue);
  Writeln(CloneOrNil(nil)=nil);CheckSameLength(vectorValue,copyValue);Writeln('same');
  Writeln(LabelsToInts(new Vector(Arr(1.0+1e-13,-2.0-1e-13,0.0))));
  Writeln(IntsToLabels(new integer[0]).Length,'|',LabelsToInts(new Vector(0)).Length);
end.

uses MLUtilsABC;
begin
  var value:=IntsToLabels(Arr(1,2));Writeln(value.GetType.Name,'|',LabelsToInts(value));
  var convertValues:=LabelsToInts;Writeln(convertValues(value));
  var cloneValues:=CloneOrNil;Writeln(cloneValues(value));
  var validate:=CheckSameLength;validate(value,cloneValues(value));Writeln('same');
end.

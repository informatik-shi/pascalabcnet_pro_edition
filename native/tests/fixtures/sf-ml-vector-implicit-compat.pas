uses MLUtilsABC;
begin
  Writeln(LabelsToInts(Arr(1,2)));Writeln(LabelsToInts(Arr(1.0,2.0)));
  Writeln(CloneOrNil(Arr(3,4)));CheckSameLength(Arr(1),Arr(2.0));Writeln('same');
end.

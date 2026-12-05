uses MLUtilsABC;
type Container=class
  value:=IntsToLabels(Arr(1,2));
end;
begin
  var instance:=new Container;Writeln(LabelsToInts(instance.value));
end.

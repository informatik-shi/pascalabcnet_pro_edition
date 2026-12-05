uses MLUtilsABC,LinearAlgebraML,System.Collections.Generic;
type Ints=array of integer;
function LabelsToInts(value:integer):integer:=value+7;
begin
  var convertValues:Vector->Ints:=MLUtilsABC.LabelsToInts;
  var fromValues:Ints->Vector:=MLUtilsABC.IntsToLabels;
  var copyValues:Vector->Vector:=CloneOrNil;
  var validate:(Vector,Vector)->():=CheckSameLength;
  var original:=fromValues(Arr(-3,4));var copied:=copyValues(original);validate(original,copied);
  Writeln(convertValues(original),'|',convertValues(copied),'|',LabelsToInts(2));
  var again:Vector->Ints:=MLUtilsABC.LabelsToInts;
  Writeln(convertValues=again,'|',EqualityComparer&<Vector->Ints>.Default.Equals(convertValues,again));
end.

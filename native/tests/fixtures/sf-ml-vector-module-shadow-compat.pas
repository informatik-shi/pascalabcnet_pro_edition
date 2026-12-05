uses MLUtilsABC,LinearAlgebraML;
type MLUtilsABC=class
  static function LabelsToInts(value:integer):integer:=value+20;
end;
begin
  var v:=new Vector(Arr(1,2));Writeln(LabelsToInts(v));
  Writeln(MLUtilsABC.LabelsToInts(3));
end.

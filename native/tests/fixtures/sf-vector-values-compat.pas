uses LinearAlgebraML;
type Vec = LinearAlgebraML.Vector;
begin
  var zeros := new Vector(3); Writeln(zeros.Length,'|',zeros);
  var source := Arr(-2,0,3); var ints := new Vec(source); source[0]:=99; Writeln(ints);
  var empty := new Vector(0); Writeln(empty.Length,'|',empty,'|',empty.ToArray.Length);
  var value := new Vec(Arr(1.235,-0.00000123,1e-8,1e12));
  Vector.DefaultStringFormat:=nil; Writeln(value);
  Vec.DefaultStringFormat:=''; Writeln(value);
  LinearAlgebraML.Vector.DefaultStringFormat:='F3'; Writeln(value);
  var copyValue: ()->Vector := value.Clone; var getArray: ()->array of real := value.ToArray;
  var cloned:=copyValue(); cloned[1]:=7; var copied:=getArray(); copied[0]:=9;
  Writeln(value[0],'|',value[1],'|',cloned[1],'|',copied[0]);
  Writeln(value.GetType.BaseType.Name);
end.

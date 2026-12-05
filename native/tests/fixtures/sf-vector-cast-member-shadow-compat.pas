uses LinearAlgebraML;
type Worker=class
  function Vector(values:array of integer):integer:=values.Length+10;
  function Run:integer:=Vector(Arr(1,2));
end;
begin var instance:=new Worker;Writeln(instance.Run);end.

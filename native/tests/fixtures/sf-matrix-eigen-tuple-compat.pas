uses LinearAlgebraML;
type ResultPair=(Vector,Matrix);
function Decompose(value:Matrix):ResultPair:=value.EigenSymmetric();
function Flag(n:integer:=9):integer:=n;
begin
 var value:=Matrix.Identity(2);var first:ResultPair:=Decompose(value);Writeln(first.Item1,'|',first.Item2);
 var saved:(real,integer)->ResultPair:=value.EigenSymmetric;var second:=saved(1e-12,100);Writeln(second.Item1,'|',second.Item2,'|',Flag());
end.

uses LinearAlgebraML;
type Matrix=class public static function Identity(value:integer):integer:=value+10;end;
begin Writeln(Matrix.Identity(2),'|',LinearAlgebraML.Matrix.Identity(1));end.

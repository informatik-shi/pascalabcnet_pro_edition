uses LinearAlgebraML;
type Container=class public value:=Matrix.Identity(2);end;
begin
 var instanceValue:=new Container;Writeln(instanceValue.value);
 var created:=Matrix.Create(1,2);created[0,0]:=3;Writeln(created);
 var source:=new Vector(Arr(1,2));var make:real->():=Matrix.Identity(2).AddScaledIdentity;make(3);
end.

uses LinearAlgebraML;
function Choose(value:array[,] of real):string:='rect';
function Choose(value:Matrix):string:='matrix';
function Choose(value:Object):string:='object';
function Pick(value:Matrix):string:='matrix';
function Pick(value:Object):string:='object';
begin
 var rectangular:=new real[1,1];var rows:=Arr(Arr(1,2),Arr(3));var vectors:=Arr(new Vector(Arr(1)));
 Writeln(Choose(rectangular),'|',Choose(rows),'|',Choose(vectors),'|',Pick(rectangular),'|',Pick(rows));
end.

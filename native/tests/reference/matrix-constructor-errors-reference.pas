uses LinearAlgebraML;
procedure Report(f:()->Matrix);begin try f();except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;end;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var missingData:array[,] of real;var missingRows:array of Vector;var missingVector:Vector;
  Report(()->new Matrix(-1,0));Report(()->new Matrix(0,-1));Report(()->new Matrix(missingData));Report(()->new Matrix(missingRows));
  Report(()->new Matrix(new Vector[0]));Report(()->new Matrix(new Vector[1]));Report(()->new Matrix(Arr(new Vector(0))));
  Report(()->new Matrix(Arr(new Vector(1),missingVector)));Report(()->new Matrix(Arr(new Vector(1),new Vector(2))));
 end;
end.

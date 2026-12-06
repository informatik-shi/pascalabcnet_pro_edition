uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);
  var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;
  try SolveRidge(a,rhs,-1);except on e:Exception do Writeln('negative|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(nil,nil,-1);except on e:Exception do Writeln('order-lambda|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(a,short,0);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(a,rhs,real.NaN);except on e:Exception do Writeln('nan-lambda|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(nan,rhs,1);except on e:Exception do Writeln('nan-a|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(new Matrix(0,2),new Vector(0),0);except on e:Exception do Writeln('zero-rows|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(new Matrix(1,1),new Vector(1),0);except on e:Exception do Writeln('rank-zero|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(nil,rhs,0);except on e:Exception do Writeln('nil-a|',e.GetType.Name,'|',e.Message);end;
  try SolveRidge(a,nil,0);except on e:Exception do Writeln('nil-b|',e.GetType.Name,'|',e.Message);end;
 end;
end.

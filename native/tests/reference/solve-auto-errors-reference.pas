uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var zero:=new Matrix(2,2);
  var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;
  var infinite:=Matrix.Identity(2);infinite[0,0]:=real.NegativeInfinity;
  var asym:=Matrix.Identity(2);asym[0,1]:=1;
  try SolveAuto(new Matrix(1,2),short);except on e:Exception do Writeln('rectangle|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(a,short);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(asym,short);except on e:Exception do Writeln('length-before-fallback|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(zero,rhs);except on e:Exception do Writeln('zero|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(nan,rhs);except on e:Exception do Writeln('nan|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(infinite,rhs);except on e:Exception do Writeln('negative-infinity|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(nil,rhs);except on e:Exception do Writeln('nil-a|',e.GetType.Name,'|',e.Message);end;
  try SolveAuto(a,nil);except on e:Exception do Writeln('nil-b|',e.GetType.Name,'|',e.Message);end;
 end;
end.

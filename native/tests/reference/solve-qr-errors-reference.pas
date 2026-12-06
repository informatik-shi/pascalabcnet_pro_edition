uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var a:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);var zero:=new Matrix(2,2);
  var tiny:=new Matrix(1,1);tiny[0,0]:=1e-15;var underflow:=new Matrix(1,1);underflow[0,0]:=1e-200;
  try SolveLeastSquaresQR(a,short);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(new Matrix(1,2),new Vector(0));except on e:Exception do Writeln('length-before-shape|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(new Matrix(1,2),short);except on e:Exception do Writeln('shape|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(new Matrix(0,1),new Vector(0));except on e:Exception do Writeln('zero-rows|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(zero,rhs);except on e:Exception do Writeln('zero|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(tiny,short);except on e:Exception do Writeln('tiny|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(underflow,short);except on e:Exception do Writeln('underflow|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(nil,rhs);except on e:Exception do Writeln('nil-a|',e.GetType.Name,'|',e.Message);end;
  try SolveLeastSquaresQR(a,nil);except on e:Exception do Writeln('nil-b|',e.GetType.Name,'|',e.Message);end;
 end;
end.

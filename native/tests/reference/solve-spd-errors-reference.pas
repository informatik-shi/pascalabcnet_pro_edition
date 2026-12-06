uses LinearAlgebraML;
begin
  foreach var locale in Arr('ru','en') do begin
    __CONFIG__['locale']:=locale;
    var square:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);
    var rectangle:=new Matrix(1,2);var asym:=Matrix.Identity(2);asym[0,1]:=1;
    var indefinite:=Matrix.Identity(2);indefinite[1,1]:=-1;
    var zero:=new Matrix(1,1);var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;
    try SolveSPD(rectangle,short);except on e:Exception do Writeln('rectangle|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(square,short);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(asym,short);except on e:Exception do Writeln('order|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(asym,rhs);except on e:Exception do Writeln('asym|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(indefinite,rhs);except on e:Exception do Writeln('indefinite|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(zero,short);except on e:Exception do Writeln('zero|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(nan,rhs);except on e:Exception do Writeln('nan|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(nil,rhs);except on e:Exception do Writeln('nil-a|',e.GetType.Name,'|',e.Message);end;
    try SolveSPD(square,nil);except on e:Exception do Writeln('nil-b|',e.GetType.Name,'|',e.Message);end;
  end;
end.

uses LinearAlgebraML;
begin
  foreach var locale in Arr('ru','en') do begin
    __CONFIG__['locale']:=locale;
    var square:=Matrix.Identity(2);var short:=new Vector(1);var rhs:=new Vector(2);
    var rectangle:=new Matrix(1,2);var zero:=new Matrix(2,2);
    var rank1:=new Matrix(2,2);rank1[0,0]:=1;rank1[0,1]:=2;rank1[1,0]:=2;rank1[1,1]:=4;
    var nan:=Matrix.Identity(2);nan[0,0]:=real.NaN;var infinite:=Matrix.Identity(2);infinite[0,0]:=real.PositiveInfinity;
    try Solve(rectangle,short);except on e:Exception do Writeln('rectangle|',e.GetType.Name,'|',e.Message);end;
    try Solve(square,short);except on e:Exception do Writeln('length|',e.GetType.Name,'|',e.Message);end;
    try Solve(zero,short);except on e:Exception do Writeln('order|',e.GetType.Name,'|',e.Message);end;
    try Solve(zero,rhs);except on e:Exception do Writeln('zero|',e.GetType.Name,'|',e.Message);end;
    try Solve(rank1,rhs);except on e:Exception do Writeln('rank1|',e.GetType.Name,'|',e.Message);end;
    try Solve(nan,rhs);except on e:Exception do Writeln('nan|',e.GetType.Name,'|',e.Message);end;
    try Solve(infinite,rhs);except on e:Exception do Writeln('infinite|',e.GetType.Name,'|',e.Message);end;
    try Solve(nil,rhs);except on e:Exception do Writeln('nil-a|',e.GetType.Name,'|',e.Message);end;
    try Solve(square,nil);except on e:Exception do Writeln('nil-b|',e.GetType.Name,'|',e.Message);end;
  end;
end.

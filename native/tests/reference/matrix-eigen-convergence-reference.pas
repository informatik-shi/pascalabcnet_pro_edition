uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var huge:=new Matrix(2,2);huge[0,0]:=1e308;huge[0,1]:=1e308;huge[1,0]:=1e308;huge[1,1]:=1e308;
  try huge.EigenSymmetric(1e-12,1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  var bad:=new Matrix(3,3);bad[0,0]:=-1e308;bad[1,1]:=1e308;bad[0,1]:=1e308;bad[1,0]:=1e308;bad[0,2]:=1;bad[2,0]:=1;bad[1,2]:=1;bad[2,1]:=1;
  try bad.EigenSymmetric(1e-12,4);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  var third:=new Matrix(3,3);third[0,0]:=4;third[0,1]:=1;third[0,2]:=1;third[1,0]:=1;third[1,1]:=3;third[2,0]:=1;third[2,2]:=2;
  try third.EigenSymmetric(1e-12,1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 end;
end.

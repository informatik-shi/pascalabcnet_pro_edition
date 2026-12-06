uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  try Matrix.Identity(-1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try Matrix.OuterProduct(nil,new Vector(1));except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try Matrix.OuterProduct(new Vector(1),nil);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  var empty:=new Matrix(0,3);try empty.FrobeniusNorm;except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  var nonsquare:=new Matrix(1,2);try nonsquare.AddScaledIdentity(1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 end;
end.

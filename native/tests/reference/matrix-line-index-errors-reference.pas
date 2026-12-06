uses LinearAlgebraML;
begin
 var value:=new Matrix(2,3);
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  try value.Row(-1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try value.Col(3);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try value.GetRow(-1);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
  try value.GetCol(3);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 end;
end.

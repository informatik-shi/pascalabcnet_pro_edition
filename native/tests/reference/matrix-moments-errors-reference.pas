uses LinearAlgebraML;
begin
 foreach var locale in Arr('ru','en') do begin
  __CONFIG__['locale']:=locale;
  var noRows:=new Matrix(0,3);
  var noCols:=new Matrix(2,0);
  try noRows.ColumnMeans;except on e:Exception do Writeln('CM0|',e.GetType.Name,'|',e.Message);end;
  try noRows.ColumnVariances;except on e:Exception do Writeln('CV0|',e.GetType.Name,'|',e.Message);end;
  try noRows.ColumnStd;except on e:Exception do Writeln('CS0|',e.GetType.Name,'|',e.Message);end;
  try noRows.RowMeans;except on e:Exception do Writeln('RM0|',e.GetType.Name,'|',e.Message);end;
  try noCols.RowMeans;except on e:Exception do Writeln('RM1|',e.GetType.Name,'|',e.Message);end;
  try noRows.RowVariances;except on e:Exception do Writeln('RV0|',e.GetType.Name,'|',e.Message);end;
  try noCols.RowVariances;except on e:Exception do Writeln('RV1|',e.GetType.Name,'|',e.Message);end;
  try noRows.RowStd;except on e:Exception do Writeln('RS0|',e.GetType.Name,'|',e.Message);end;
  try noCols.RowStd;except on e:Exception do Writeln('RS1|',e.GetType.Name,'|',e.Message);end;
 end;
end.

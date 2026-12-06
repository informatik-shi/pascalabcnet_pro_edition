uses LinearAlgebraML;begin foreach var locale in Arr('ru','en') do begin __CONFIG__['locale']:=locale;var nonsquare:=new Matrix(1,2);var nonfinite:=new Matrix(2,2);nonfinite[0,1]:=real.NaN;var value:=Matrix.Identity(2);var asymmetric:=new Matrix(2,2);asymmetric[0,1]:=1;var pair:=new Matrix(2,2);pair[0,0]:=2;pair[0,1]:=1;pair[1,0]:=1;pair[1,1]:=2;var empty:=new Matrix(0,0);var one:=new Matrix(1,1);
try nonsquare.EigenSymmetric(0,0);except on e:Exception do Writeln('nonsquare.EigenSymmetric(0,0)|',e.GetType.Name,'|',e.Message);end;
try nonfinite.EigenSymmetric(0,0);except on e:Exception do Writeln('nonfinite.EigenSymmetric(0,0)|',e.GetType.Name,'|',e.Message);end;
try value.EigenSymmetric(0);except on e:Exception do Writeln('value.EigenSymmetric(0)|',e.GetType.Name,'|',e.Message);end;
try value.EigenSymmetric(-1);except on e:Exception do Writeln('value.EigenSymmetric(-1)|',e.GetType.Name,'|',e.Message);end;
try value.EigenSymmetric(real.NaN);except on e:Exception do Writeln('value.EigenSymmetric(real.NaN)|',e.GetType.Name,'|',e.Message);end;
try value.EigenSymmetric(1e-12,0);except on e:Exception do Writeln('value.EigenSymmetric(1e-12,0)|',e.GetType.Name,'|',e.Message);end;
try value.EigenSymmetric(1e-12,-1);except on e:Exception do Writeln('value.EigenSymmetric(1e-12,-1)|',e.GetType.Name,'|',e.Message);end;
try asymmetric.EigenSymmetric;except on e:Exception do Writeln('asymmetric.EigenSymmetric|',e.GetType.Name,'|',e.Message);end;
try pair.EigenSymmetric(1e-12,1);except on e:Exception do Writeln('pair.EigenSymmetric(1e-12,1)|',e.GetType.Name,'|',e.Message);end;
try empty.EigenSymmetric(real.NaN);except on e:Exception do Writeln('empty.EigenSymmetric(real.NaN)|',e.GetType.Name,'|',e.Message);end;
try one.EigenSymmetric(real.NaN);except on e:Exception do Writeln('one.EigenSymmetric(real.NaN)|',e.GetType.Name,'|',e.Message);end;
end;end.

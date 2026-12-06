uses LinearAlgebraML;begin foreach var locale in Arr('ru','en') do begin __CONFIG__['locale']:=locale;var nonfinite:=new Matrix(1,2);nonfinite[0,1]:=real.NaN;var empty:=new Matrix(0,0);var noRows:=new Matrix(0,2);var one:=new Matrix(1,2);var regular:=new Matrix(2,2);var zeroCols:=new Matrix(2,0);var huge:=new Matrix(2,1);huge[0,0]:=1e308;huge[1,0]:=1e308;
try nonfinite.PCA(0);except on e:Exception do Writeln('nonfinite.PCA(0)|',e.GetType.Name,'|',e.Message);end;
try empty.PCA(0);except on e:Exception do Writeln('empty.PCA(0)|',e.GetType.Name,'|',e.Message);end;
try empty.PCA(1);except on e:Exception do Writeln('empty.PCA(1)|',e.GetType.Name,'|',e.Message);end;
try noRows.PCA(1);except on e:Exception do Writeln('noRows.PCA(1)|',e.GetType.Name,'|',e.Message);end;
try one.PCA(1);except on e:Exception do Writeln('one.PCA(1)|',e.GetType.Name,'|',e.Message);end;
try regular.PCA(-1);except on e:Exception do Writeln('regular.PCA(-1)|',e.GetType.Name,'|',e.Message);end;
try regular.PCA(3);except on e:Exception do Writeln('regular.PCA(3)|',e.GetType.Name,'|',e.Message);end;
try zeroCols.PCA(1);except on e:Exception do Writeln('zeroCols.PCA(1)|',e.GetType.Name,'|',e.Message);end;
try huge.PCA(1);except on e:Exception do Writeln('huge.PCA(1)|',e.GetType.Name,'|',e.Message);end;
end;end.

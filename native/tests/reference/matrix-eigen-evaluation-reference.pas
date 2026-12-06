uses LinearAlgebraML;
function Tolerance:real;begin Write('T');Result:=0;end;
function Iterations:integer;begin Write('M');Result:=0;end;
procedure Capture(value:Matrix);begin var saved:(real,integer)->(Vector,Matrix):=value.EigenSymmetric;end;
begin
 var missing:Matrix;
 try missing.EigenSymmetric;except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 try Capture(missing);except on e:Exception do Writeln(e.GetType.Name,'|',e.Message);end;
 var nonfinite:=new Matrix(2,2);nonfinite[0,1]:=real.NaN;
 try nonfinite.EigenSymmetric(Tolerance(),Iterations());except on e:Exception do Writeln('|',e.GetType.Name,'|',e.Message);end;
end.

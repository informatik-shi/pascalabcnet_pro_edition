uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  foreach var scale in Arr(1e-300,1e-200,1e-100,1.0,1e100,1e200,1e300) do begin
    var a:=new Matrix(1,1);a[0,0]:=scale;
    var b:=new Vector(Arr(scale));Writeln('scale|',SolveSPD(a,b));
  end;
  for var n:=0 to 8 do begin
    var lower:=new Matrix(n,n);
    for var i:=0 to n-1 do for var j:=0 to i do
      lower[i,j]:=if i=j then i+2 else ((i*11+j*7) mod 13-6)/9;
    var a:=lower*lower.Transpose;
    for var shift:=-2 to 2 do begin
      var exact:=new Vector(n);for var i:=0 to n-1 do exact[i]:=(i+1)*(shift+0.25);
      var b:=a*exact;var x:=SolveSPD(a,b);
      Writeln(n,'|',shift,'|',x,'|',(x-exact).Norm<1e-10,'|',(a*x-b).Norm<1e-10);
    end;
  end;
  var diagonal:=Matrix.Identity(3);diagonal[0,0]:=real.PositiveInfinity;diagonal[2,2]:=real.PositiveInfinity;
  Writeln('infinite|',SolveSPD(diagonal,new Vector(Arr(1.0,2.0,3.0))));
end.
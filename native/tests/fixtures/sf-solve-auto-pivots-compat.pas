uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  for var n:=1 to 5 do begin
    var lower:=Matrix.Identity(n);var upper:=new Matrix(n,n);
    for var i:=0 to n-1 do for var j:=0 to n-1 do begin
      if i>j then lower[i,j]:=(i+j+1)/9;
      if i=j then upper[i,j]:=i+2;
      if i<j then upper[i,j]:=(i-j+2)/7;
    end;
    var product:=lower*upper;var a:=new Matrix(n,n);
    for var i:=0 to n-1 do for var j:=0 to n-1 do a[i,j]:=product[(i+1) mod n,j];
    var b:=new Vector(n);for var i:=0 to n-1 do b[i]:=i+0.25;
    var x:=SolveAuto(a,b);Writeln(n,'|',x,'|',(a*x-b).Norm<1e-10);
  end;
end.

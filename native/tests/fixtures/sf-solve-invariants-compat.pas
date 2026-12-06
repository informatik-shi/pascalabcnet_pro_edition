uses LinearAlgebraML;
begin
  for var n:=1 to 7 do begin
    var a:=new Matrix(n,n);
    for var i:=0 to n-1 do for var j:=0 to n-1 do begin
      var sourceRow:=(i+1) mod n;
      a[i,j]:=if sourceRow=j then n+2 else (sourceRow-j)/10;
    end;
    var target:=new Vector(n);for var i:=0 to n-1 do target[i]:=i-3;
    var rhs:=a*target;var result:=Solve(a,rhs);
    Writeln(n,'|',(result-target).Norm<1e-10,'|',(a*result-rhs).Norm<1e-10);
    result[0]:=99;Writeln((a*target-rhs).Norm<1e-10);
  end;
end.

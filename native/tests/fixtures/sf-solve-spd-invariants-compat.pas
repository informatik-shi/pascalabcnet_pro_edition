uses LinearAlgebraML;
begin
  Vector.DefaultStringFormat:='G17';
  var a:=Matrix.Identity(2);a[0,1]:=1e-13;var b:=new Vector(Arr(2.0,3.0));
  Writeln(SolveSPD(a,b),'|',a,'|',b);
  var infinite:=new Matrix(1,1);infinite[0,0]:=real.PositiveInfinity;
  Writeln(SolveSPD(infinite,new Vector(Arr(3.0))));
  Writeln(SolveSPD(infinite,new Vector(Arr(real.PositiveInfinity))));
  Writeln(SolveSPD(Matrix.Identity(1),new Vector(Arr(real.NaN))));
  var sum:=0.0;
  for var n:=1 to 5 do begin
    var lower:=new Matrix(n,n);
    for var i:=0 to n-1 do for var j:=0 to i do lower[i,j]:=if i=j then i+2 else (i+j+1)/7;
    var spd:=lower*lower.Transpose;var target:=new Vector(n);
    for var i:=0 to n-1 do target[i]:=i-2;
    var rhs:=spd*target;var result:=SolveSPD(spd,rhs);
    Writeln(n,'|',(result-target).Norm<1e-10,'|',(spd*result-rhs).Norm<1e-10);
    sum+=result.Sum;
  end;
  Writeln(Abs(sum+10)<1e-10);
end.

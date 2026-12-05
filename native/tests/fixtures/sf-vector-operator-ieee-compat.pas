uses LinearAlgebraML;
function LeftValue:Vector;begin Write('L');Result:=new Vector(Arr(1,2));end;
function RightValue:Vector;begin Write('R');Result:=new Vector(Arr(3,4));end;
function Scalar:real;begin Write('S');Result:=2;end;
begin
 Writeln('|',LeftValue+RightValue);Writeln('|',Scalar*LeftValue);Writeln('|',LeftValue/Scalar);
 var v:=new Vector(Arr(real.PositiveInfinity,real.NaN,1.0));Writeln(v*0.0,'|',v/real.PositiveInfinity,'|',v+real.NaN);
 Writeln(new Vector(Arr(0.0,1.0))/real.Epsilon);
 var empty:=new Vector(0);Writeln(empty+empty,'|',empty*real.NaN,'|',empty/real.NaN);
 var original:=new Vector(Arr(1.0,2.0));var copy:=original+0.0;copy[0]:=99;Writeln(original,'|',copy,'|',Object(original)=Object(copy));
end.

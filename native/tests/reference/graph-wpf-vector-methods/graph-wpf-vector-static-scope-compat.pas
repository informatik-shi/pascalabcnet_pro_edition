uses LinearAlgebraML,GraphWPF;
type Pair=GraphWPF.Vector;
     Holder=class
       function Multiply(x,y:real):real:=x+y;
     end;
var current:=Vect(2,3);var calls:=0;
function Right:Pair;
begin Inc(calls);Write('R');current:=Vect(90,91);Result:=Vect(5,7);end;
function Left:Pair;
begin Inc(calls);Write('L');Result:=Vect(1,0);end;
begin
  var Vector:=new Holder;
  Writeln(Vector.Multiply(2,3),'|',Pair.Multiply(Vect(2,3),Vect(5,7)));
  Writeln(Pair.Determinant(current,Right()),'|',current.X,'|',current.Y,'|',calls);
  Writeln(Round(GraphWPF.Vector.AngleBetween(Left(),Right()),10),'|',calls);
Window.Close;
end.

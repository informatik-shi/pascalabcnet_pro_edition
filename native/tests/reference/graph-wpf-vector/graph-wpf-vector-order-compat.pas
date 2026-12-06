uses GraphWPF;
var current:=Vect(1,2);
function Shift:Vector;
begin current:=Vect(10,20);Result:=Vect(3,4);end;
function Scale:real;
begin current:=Vect(30,40);Result:=2;end;
function EqualValue:Vector;
begin current.X:=3;current.Y:=4;Result:=Vect(1,2);end;
begin
  var sum:=current+Shift();Writeln(sum.X,'|',sum.Y,'|',current.X,'|',current.Y);
  current:=Vect(1,2);var quotient:=current/Scale();Writeln(quotient.X,'|',quotient.Y,'|',current.X,'|',current.Y);
  current:=Vect(1,2);Writeln(current=EqualValue(),'|',current.X,'|',current.Y);
Window.Close;
end.

uses LinearAlgebraML,GraphWPF;
type Pair=GraphWPF.Vector;
     Holder=class
       value:Pair:=GraphWPF.Vect(3,4);
     end;
function Vect(x,y:integer):integer:=42;
begin
  var v:Vector:=GraphWPF.Vect(3,4);
  var h:=new Holder;Writeln(h.value.X,'|',h.value.Y);
  var z:Pair;Writeln(z.X,'|',z.Y);
  Writeln(v.Length,'|',Vect(1,2),'|',v.Norm.X,'|',v.Ortog.Y);
  var exact:=Vect(1.0,2.0);Writeln(exact.X,'|',exact.Y);
  var wide:=new LinearAlgebraML.Vector(Arr(1.0,2.0,3.0));Writeln(wide.Length);
Window.Close;
end.

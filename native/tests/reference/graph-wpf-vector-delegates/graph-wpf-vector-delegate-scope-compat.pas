uses GraphWPF;
type Pair=GraphWPF.Vector;
     Holder=class
       factory:(real,real)->Pair:=Vect;
     end;
function Vect(x,y:integer):integer:=x+y;
begin
  var factory:(real,real)->Pair:=Vect;
  var own:(integer,integer)->integer:=Vect;
  var h:=new Holder;var value:=h.factory(3,4);
  Writeln(value.X,'|',value.Y,'|',own(2,5));
  var fromLibrary:=factory(6,8);Writeln(fromLibrary.X,'|',fromLibrary.Y);
  var Vector:=17;
  var qualified:(Pair,Pair)->real:=GraphWPF.Vector.CrossProduct;
  Writeln(Vector,'|',qualified(GraphWPF.Vect(1,0),GraphWPF.Vect(0,1)));
Window.Close;
end.

uses GraphABC;
var current:=Pnt(3,5);calls:=0;
function Factor:real;
begin calls+=1;current.X:=99;Result:=0.5;end;
function Make:Point;
begin calls+=1;Result:=Pnt(1,3);end;
begin
  Writeln((Pnt(1,3)*0.5).ToString,'|',(Pnt(-1,-3)*0.5).ToString);
  Writeln((Pnt(3,5)*0.5).ToString,'|',(Pnt(-3,-5)*0.5).ToString);
  Writeln((Pnt(7,-9)*2).ToString,'|',(Pnt(7,-9)*Single(0.5)).ToString);
  Writeln((current*Factor()).ToString,'|',current.ToString,'|',calls);
  Writeln((Make()*2.0).ToString,'|',calls);
end.

uses LinearAlgebraML;
type Holder=class
 public
  value:Matrix;
  function Answer(n:integer:=7):integer:=n;
end;
function other(n:integer:=11):integer:=n;
begin
 var h:=new Holder;h.value:=Matrix.Identity(2);
 Writeln(h.Answer,'|',other(),'|',h.value.IsSymmetric);
 var saved:real->boolean:=h.value.IsSymmetric;Writeln(saved(0));
end.

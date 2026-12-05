function Choose(f:real->boolean):integer:=1;
function Choose(f:(real,integer)->boolean):integer:=2;
begin Writeln(Choose(x->true),'|',Choose((x,i)->true));end.

uses MLUtilsABC;
type Holder=class
public function UniqueLabels(value:integer):integer:=value+20;
end;
begin
  var MLUtilsABC:=new Holder;Writeln(MLUtilsABC.UniqueLabels(2));
  Writeln(UniqueLabels(Arr('aa','bb','aa')));
end.

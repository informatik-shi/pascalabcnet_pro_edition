program SFTuplePrintStateReference;
uses SF;
var current:(Object,integer);
type Item=class
  public function ToString:string;override;
  begin current:=(Object(7),9);Result:='v';end;
end;
function Source:(integer,string);begin Write('S');Result:=(1,'hi');end;
begin
  var fromFactory:=Source.Pr;Writeln('|',fromFactory.Item2);
  var entry:=new Item;current:=(Object(entry),2);var saved:=current.Pr;Writeln('|',saved.Item2,'|',current.Item2);
  PrintDelimDefault:='|';var pair:=(1,'hi');var same:=pair.Pr;Writeln(same.Item1);
end.
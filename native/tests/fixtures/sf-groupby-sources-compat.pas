uses SF,System.Linq;
type FixedData=array[3..5] of integer;
begin
  var fixedItems:FixedData;fixedItems[3]:=3;fixedItems[4]:=2;fixedItems[5]:=1;
  foreach var entry in fixedItems.GrBy(value->value mod 2) do Writeln(entry.Key,'|',entry.ToArray);
  var listItems:=new List<integer>;listItems.Add(4);listItems.Add(3);var groups:=listItems.GrBy(value->value mod 2);listItems.Add(2);
  foreach var entry in groups do Writeln(entry.Key,'|',entry.ToArray);
  var text:='aba';foreach var entry in text.GrBy(value->value) do Writeln(entry.Key,'|',entry.Count);
  var seqItems:=Seq(2,1,2);foreach var entry in seqItems.GrBy(value->value) do Writeln(entry.Key,'|',entry.ToArray);
end.
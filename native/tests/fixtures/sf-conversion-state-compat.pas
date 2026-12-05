program SFConversionStateReference;
uses SF;
type Item=record Count:integer;Data:array of integer;end;
begin
  var items:=new List<integer>;items.Add(1);items.Add(1);items.Add(2);
  var distinct:=items.Dst;var snapshot:=items.ToA;items.Add(3);
  Writeln(snapshot,'|',distinct.ToA);
  var original:=Arr(1,1,2);var deferred:=original.Dst;original:=Arr(9);Writeln(deferred.ToA);
  var entry:Item;entry.Count:=7;entry.Data:=Arr(1);var records:=Arr(entry);var copies:=records.ToA;
  copies[0].Count:=9;copies[0].Data[0]:=5;Writeln(records[0].Count,'|',records[0].Data[0]);
  var text:='abc';Writeln(text.ToA,'|',text.ToL,'|',text.ToHS.Count,'|',text.ToSS.ToArray);
end.
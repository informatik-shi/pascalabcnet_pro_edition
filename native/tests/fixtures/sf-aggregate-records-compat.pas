program SFAggregateRecordsReference;
uses SF;
type Accumulator=record Value,Calls:integer;end;
Entry=record Value:integer;end;
function Sum(acc:Accumulator;x:integer):Accumulator;
begin Inc(acc.Calls);acc.Value+=x;Result:=acc;end;
function EntrySum(acc:integer;x:Entry):integer;
begin Inc(x.Value);Result:=acc+x.Value;end;
function ArraySum(acc:array of integer;x:integer):array of integer;
begin acc[0]+=x;Result:=acc;end;
begin
  var seed:Accumulator;seed.Value:=10;var a:=Arr(1,2,3);var resultValue:=a.Agr(seed,Sum);Writeln(resultValue.Value,'|',resultValue.Calls,'|',seed.Value,'|',seed.Calls);
  var first:Entry;first.Value:=7;var entries:=Arr(first);Writeln(entries.Agr(0,EntrySum),'|',entries[0].Value);
  var arraySeed:=Arr(10);var arrayResult:=a.Agr(arraySeed,ArraySum);Writeln(arrayResult[0],'|',arraySeed[0],'|',arrayResult=arraySeed);
  var text:='abc';Writeln(text.Agr('',(acc,c)->acc+c));
end.
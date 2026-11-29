type ItemRecord=record n:integer;data:array of integer;end;
begin
  var value:ItemRecord;value.n:=1;value.data:=new integer[1](3);
  var source:=new ItemRecord[1](value);var copied:=Arr&<ItemRecord>(source);
  copied[0].n:=9;copied[0].data[0]:=8;
  Writeln(source[0].n,'|',source[0].data[0]);
end.

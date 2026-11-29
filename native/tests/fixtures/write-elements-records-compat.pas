program WriteElementsRecords;
type
  Entry=record number:integer;flag:boolean;end;
procedure SaveFrom(start:integer);
begin
  WriteElements('write-elements-nested.bin',Range(start,start+2));
end;
begin
  var first:Entry;first.number:=42;first.flag:=true;
  var last:Entry;last.number:=-7;last.flag:=false;
  PABCExtensions.WriteElements&<Entry>('write-elements-record.bin',Arr(first,last));
  var records:=OpenFile&<Entry>('write-elements-record.bin');
  var a:=records.Read;var b:=records.Read;records.Close;
  Writeln(a.number,'|',a.flag,'|',b.number,'|',b.flag);
  SaveFrom(8);var integers:=OpenFileInteger('write-elements-nested.bin');
  Writeln(integers.Read3);integers.Close;
  var writer:procedure(fname:string;values:sequence of integer):=WriteElements&<integer>;
  writer('write-elements-value.bin',Seq(4,5));
  var explicitWriter:procedure(fname:string;values:sequence of integer):=PABCExtensions.WriteElements&<integer>;
  explicitWriter('write-elements-explicit.bin',Seq(6,7));
  integers:=OpenFileInteger('write-elements-value.bin');Writeln(integers.Read2);integers.Close;
  integers:=OpenFileInteger('write-elements-explicit.bin');Writeln(integers.Read2);integers.Close;
end.

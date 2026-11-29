program BufferRecordPrint;
uses Collections;
type P=record x:integer;end;
begin
 var item:P;
 var values:=new Collections.SimpleSet<P>;values.Add(item);values.Print;Writeln('|');
 var nodes:=new Collections.LinkedList<P>;nodes.AddLast(item);nodes.Print;Writeln('|');
end.

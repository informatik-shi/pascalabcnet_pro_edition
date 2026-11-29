program CollectionArrayNames;
uses Collections;
type Entry=record
 public data:^integer;
 function ToString:string;override;begin Write('unexpected');Result:='entry';end;
end;
Entries=array of Entry;IntArray=array of integer;Jagged=array of IntArray;
begin
 var arrayValues:=new Entry[1];var items:=new Collections.Stack<Entries>;items.Push(arrayValues);Writeln(items.ToString);
 var nestedValues:Jagged:=Arr&<IntArray>(Arr(1,2));var queue:=new Collections.Queue<Jagged>;queue.Enqueue(nestedValues);Writeln(queue.ToString);
var emptyKeys:=new AssocArray<array of integer,string>;emptyKeys.Print;var emptyValues:=new AssocArray<string,array of integer>;Writeln('empty|',emptyValues.ToString);end.

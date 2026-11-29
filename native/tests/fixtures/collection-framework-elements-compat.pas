program CollectionFrameworkElements;
uses System,System.Collections.Generic,System.Text,Collections;
type IntArray=array of integer;FixedValue=array[1..2] of integer;Pair=Tuple<integer,string>;
begin
 var values:=Arr(1,2);
 var arrays:=new Collections.Stack<IntArray>;arrays.Push(values);Writeln('array|',arrays.ToString);
 var matrix:=new integer[1,2];var matrices:=new Collections.Queue<array[,] of integer>;matrices.Enqueue(matrix);Writeln('matrix|',matrices.ToString);
 var tuples:=new SimpleSet<Pair>;tuples.Add((1,'text'));Writeln('tuple|',tuples.ToString);
 var lists:=new Collections.Stack<List<integer>>;lists.Push(new List<integer>);Writeln('list|',lists.ToString);
 var builders:=new Collections.Queue<StringBuilder>;builders.Enqueue(new StringBuilder('text'));Writeln('builder|',builders.ToString);
 var dates:=new DynArray<DateTime>;dates.Add(new DateTime(2020,1,2));Writeln('date|',dates.ToString);
 var spans:=new SimpleSet<TimeSpan>;spans.Add(TimeSpan.FromSeconds(2));Writeln('span|',spans.ToString);
 var map:=new AssocArray<IntArray,Pair>;map[values]:=(2,'pair');Writeln('map|',map.ToString);
 var linked:=new Collections.LinkedList<IntArray>;linked.AddLast(values);Writeln('linked|',linked.ToString);
end.

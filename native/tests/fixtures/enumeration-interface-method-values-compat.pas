uses System,System.Collections.Generic;
begin
 var source:IEnumerable<integer>:=Arr(3,5,7);var getIterator:()->IEnumerator<integer>:=source.GetEnumerator;source:=nil;
 var iterator:=getIterator();var move:()->boolean:=iterator.MoveNext;var dispose:()->():=iterator.Dispose;
 Writeln(move(),'|',iterator.Current);Writeln(move(),'|',iterator.Current);
 var saved:=iterator;iterator:=nil;Writeln(move(),'|',saved.Current,'|',move());dispose();Writeln('disposed');
 var second:=getIterator();Writeln(second.MoveNext,'|',second.Current);
 var nested:IEnumerable<integer>:=new List<integer>(Arr(9,11));var factory:()->IEnumerator<integer>:=nested.GetEnumerator;var cursor:=factory();var advance:()->boolean:=cursor.MoveNext;Writeln(advance(),'|',cursor.Current);
end.
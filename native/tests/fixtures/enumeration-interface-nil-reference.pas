uses System,System.Collections.Generic;
begin
 var source:IEnumerable<integer>;try var method:()->IEnumerator<integer>:=source.GetEnumerator;Writeln('get|bound');except on e:Exception do Writeln('get|',e.GetType.Name);end;
 var iterator:IEnumerator<integer>;try var method:()->boolean:=iterator.MoveNext;Writeln('move|bound');except on e:Exception do Writeln('move|',e.GetType.Name);end;
 try var method:()->():=iterator.Dispose;Writeln('dispose|bound');except on e:Exception do Writeln('dispose|',e.GetType.Name);end;
end.
uses SF,System.Linq,System.Collections.Generic;
procedure Inspect(value:IEnumerator<integer>);begin Writeln('generic');end;
procedure Inspect(value:System.Collections.IEnumerator);begin Writeln('nongeneric');end;
begin
  var entry:=Seq(1).GrBy(x->x).First;var inferred:=entry.GetEnumerator;Inspect(inferred);
  var typed:IEnumerator<integer>:=entry.GetEnumerator;Inspect(typed);typed.Dispose;
end.
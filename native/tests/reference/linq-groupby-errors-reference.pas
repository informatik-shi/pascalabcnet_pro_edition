uses SF,System.Linq;
var trace:string;
function MissingSource:sequence of integer;begin trace+='S';Result:=nil;end;
function GoodSelector:integer->integer;begin trace+='F';Result:=x->x;end;
begin
  try MissingSource().GroupBy(GoodSelector());except on e:System.Exception do Writeln(trace,'|',e.GetType.Name);end;
  var selector:integer->integer;try Seq(1).GroupBy(selector);except on e:System.Exception do Writeln(e.GetType.Name);end;
  var groups:=Seq(1).GroupBy(x->1 div (x-1));Writeln('created');try groups.GetEnumerator;except on e:System.Exception do Writeln(e.GetType.Name);end;
  var data:=new List<integer>;data.Add(1);var changed:=data.GroupBy(x->begin data.Add(2);Result:=x;end);try changed.GetEnumerator;except on e:System.Exception do Writeln(e.GetType.Name);end;
  var cursor:=Seq(1).GroupBy(x->x).GetEnumerator;try cursor.Reset;except on e:System.Exception do Writeln(e.GetType.Name);end;
end.
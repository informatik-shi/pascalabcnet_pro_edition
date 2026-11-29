uses System,System.Collections.Generic;
type Legacy=function(value:integer):integer;Modern=integer->integer;Pred=Predicate<integer>;
function Identity(value:integer):integer;begin Result:=value;end;
function Positive(value:integer):boolean;begin Result:=value>0;end;
begin
 var a:Legacy:=Identity;var b:Legacy:=Identity;Writeln('legacy|',a=b,'|',EqualityComparer&<Legacy>.Default.Equals(a,b));
 var c:Modern:=Identity;var d:Modern:=Identity;Writeln('modern|',c=d,'|',EqualityComparer&<Modern>.Default.Equals(c,d));
 var e:Func<integer,integer>:=Identity;var f:Func<integer,integer>:=Identity;Writeln('func|',e=f,'|',EqualityComparer&<Func<integer,integer>>.Default.Equals(e,f));
 var p:Pred:=Positive;var q:Pred:=Positive;Writeln('predicate|',p=q,'|',EqualityComparer&<Pred>.Default.Equals(p,q));
 var alias:=c;Writeln('alias|',c=alias,'|',c<>nil);var n:Modern;var n2:Modern;Writeln('nil|',n=n2,'|',n=c);
end.
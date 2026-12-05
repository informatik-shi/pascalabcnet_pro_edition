type Predicate=real->boolean;Func=integer;Action=string;
function Use(f:Predicate):boolean:=f(1);
begin
  var number:Func:=7;var text:Action:='local';var predicateValue:Predicate:=x->x>0;
  var systemValue:System.Func<integer>:=()->9;
  Writeln(number,'|',text,'|',Use(predicateValue),'|',systemValue());
end.

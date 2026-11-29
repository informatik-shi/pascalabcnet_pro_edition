program EndpointCallableElementsCompatibility;
uses Collections;
type Callback=()->integer;
function Answer:integer:=42;
begin
 var values:=new Stack<Callback>;
 values.Push(Answer);
 var savedPop:()->Callback:=values.Pop;
 var callbackValue:=savedPop();Writeln(callbackValue());
 values.Push(Answer);
 var direct:Callback:=values.Top;Writeln(direct(),'|',values.IsEmpty);
 direct:=values.Pop;Writeln(direct(),'|',values.IsEmpty);
end.

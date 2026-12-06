type Ints=array of integer;
NormalCall=function(values:Ints):Ints;
ParamsCall=function(params values:Ints):Ints;
Counter=class
 public
  function Copy(values:Ints):Ints:=values;
  function Collect(params values:Ints):Ints:=values;
end;
begin
 var instance:=new Counter;var plainFn:NormalCall:=instance.Copy;var paramsFn:ParamsCall:=instance.Collect;
 Writeln(plainFn(Arr(1,2)));Writeln(paramsFn(3,4));Writeln(paramsFn());var missing:Ints;Writeln(paramsFn(missing)=nil);
end.

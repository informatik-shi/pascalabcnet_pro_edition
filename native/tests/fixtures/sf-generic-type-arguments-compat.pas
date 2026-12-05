uses System,System.Collections.Generic;
type Values=array of List<integer>;Pair=(integer,string); Mapper=integer->string; Ints=array of integer; Nested=array of Values;
procedure Inspect(kind:System.Type);begin var args:=kind.GetGenericArguments;Writeln(kind.Name,'|',kind.IsGenericType,'|',args.Length);end;
begin
  Inspect(typeof(integer));Inspect(typeof(string));Inspect(typeof(List<integer>));Inspect(typeof(Dictionary<string,integer>));Inspect(typeof(Values));Inspect(typeof(Pair));Inspect(typeof(Mapper));Inspect(typeof(Ints));Inspect(typeof(Nested));
end.
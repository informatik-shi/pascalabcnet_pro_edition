uses MLExceptions;
type Holder=class public ER_EMPTY_DATASET:integer:=71;end;
begin
  var MLExceptions:=new Holder;Writeln(MLExceptions.ER_EMPTY_DATASET);Writeln(ER_EMPTY_DATASET);
end.
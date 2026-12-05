uses MLExceptions;
const copied=MLExceptions.ER_MODEL_NULL;
function ER_EMPTY_DATASET:integer:=27;
type Holder=class
public first:=ER_DIM_MISMATCH;second:=MLExceptions.ER_ARG_NULL;
end;
procedure CheckLocal;
begin
  var ER_DIM_MISMATCH:=42;Writeln(ER_DIM_MISMATCH,'|',MLExceptions.ER_DIM_MISMATCH.Length);
end;
begin
  var exact:string:=ER_LABELS_NOT_INTEGER;
  Writeln(ER_EMPTY_DATASET,'|',copied);CheckLocal;
  var entry:=new Holder;Writeln(entry.first,'|',entry.second);Writeln(exact);
end.
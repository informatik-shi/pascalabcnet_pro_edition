type Item=class public NaN:integer:=7;end;
Holder=class public real:=new Item;answer:=real.NaN;end;
begin var instance:=new Holder;Writeln(instance.answer.GetType.Name,'|',instance.answer);end.

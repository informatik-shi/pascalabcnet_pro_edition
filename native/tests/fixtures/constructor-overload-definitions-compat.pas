type Item=class
 public n:integer;
 constructor Create(value:integer);
 constructor Create(value:string);
 end;
constructor Item.Create(value:integer);begin n:=value;end;
constructor Item.Create(value:string);begin n:=value.Length;end;
begin var first:=new Item(7);var second:=new Item('abc');Writeln(first.n,'|',second.n);end.
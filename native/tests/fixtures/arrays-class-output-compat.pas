program ArraysClassOutput;
uses Arrays;
type Item=class
 public n:integer;
 constructor Create(value:integer);begin n:=value;end;
 function ToString:string;override;begin Write('<',n,'>');Result:='C'+n.ToString;end;
 end;
begin
 var a:=Arr(new Item(1),new Item(2));Write('A:');Arrays.WriteArray&<Item>(a,'|');Writeln(':end');
 Write('L:');Arrays.WritelnArray&<Item>(a,'|');Writeln(':end');
 Write('E:');a.Write('|');Writeln(':end');
 var matrix:=new Item[1,2];matrix[0,0]:=a[0];matrix[0,1]:=a[1];Write('M:');Arrays.WriteMatrix&<Item>(matrix,4);Writeln(':end');
 var missing:Item;var mixed:=Arr(a[0],missing,a[1]);Write('N:');Arrays.WriteArray&<Item>(mixed,'|');Writeln(':end');
end.
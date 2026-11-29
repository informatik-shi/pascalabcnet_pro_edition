uses System;
type Base=class
 public n:integer;
 constructor Create(value:integer);begin n:=value;Writeln('base-int|',n);end;
 constructor Create(value:string);begin n:=value.Length;Writeln('base-string|',n);end;
 end;
 Child=class(Base) end;
 Derived=class(Base)
 public constructor Create(value:real);begin inherited Create(integer(value));Writeln('derived-real|',n);end;
 end;
 Defaults=class
 public constructor Create(value:integer:=7);begin Writeln('default|',value);end;
 constructor Create(value:string);begin Writeln('text|',value);end;
 end;
 Numbers=class
 public constructor Create(value:integer);begin Writeln('integer|',value);end;
 constructor Create(value:byte);begin Writeln('byte|',value);end;
 end;
 Packed=class
 public constructor Create();begin Writeln('empty');end;
 constructor Create(params items:array of integer);begin Writeln('params|',items.Sum);end;
 end;
begin
 var a:=new Child(3);var b:=new Child('abc');var c:=new Derived(2);
 var d:=new Defaults;var e:=new Defaults('hello');var f:=new Numbers(1);var g:=new Numbers(byte(2));
 var h:=new Packed;var i:=new Packed(1,2);var j:=new Packed(Arr(3,4));
end.
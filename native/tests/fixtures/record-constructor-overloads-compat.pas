type R=record
 public n:integer;
 constructor Create(value:integer:=7);begin n:=value;end;
 constructor Create(value:string);begin n:=value.Length;end;
 end;
 Z=record
 public n:integer;
 constructor Create();begin n:=8;end;
 constructor Create(value:integer);begin n:=value;end;
 end;
begin var a:R;var b:=new R;var c:=new R(3);var d:=new R('abcd');var e:Z;var f:=new Z;var g:=new Z(5);Writeln(a.n,'|',b.n,'|',c.n,'|',d.n,'|',e.n,'|',f.n,'|',g.n);end.
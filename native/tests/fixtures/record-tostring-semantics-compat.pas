program RecordTextSemantics;
uses Arrays;
type Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
type Named=record
 function ToString:string;override;
 begin Result:=inherited ToString;end;
end;
begin
 var r:Counter;r.n:=10;
 Writeln(r.ToString,'|',r.n);
 Write('V:');Write(r);Writeln('|',r.n);
 var box:Object:=r;
 Writeln(box.ToString,'|',box.ToString,'|',Counter(box).n,'|',r.n);
 Write('B:');Write(box);Writeln('|',Counter(box).n);
 var f:()->string:=r.ToString;
 r.n:=100;Writeln(f(),'|',f(),'|',r.n);
 var g:()->string:=box.ToString;
 Writeln(g(),'|',g(),'|',Counter(box).n);
 var a:=Arr(r);Arrays.WritelnArray&<Counter>(a,'|');Writeln(a[0].n);
 var namedValue:Named;Writeln(namedValue.ToString);
end.

program RecordTextValues;
uses Arrays;
type EmptyText=record
 function ToString:string;override;
 begin Result:=nil;end;
end;
Counter=record
 public n:integer;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var e:EmptyText;var boxedEmpty:Object:=e;
 Writeln(e.ToString=nil,'|',boxedEmpty.ToString=nil);
 Write('E[');Write(e);Write('][');Write(boxedEmpty);Writeln(']');
 var r:Counter;r.n:=4;var boxed:Object:=r;
 Writeln(Format('{0}|{0}',boxed),'|',Counter(boxed).n);
 var items:=Arr(boxed);Arrays.WritelnArray&<Object>(items,'|');
 Writeln(Counter(boxed).n,'|',r.n);
 var t:=Tuple.Create(boxed);Writeln(t.ToString,'|',Counter(boxed).n);
end.

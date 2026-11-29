program RecordOverrideUnsupportedFields;
uses Arrays;
type PointerText=record
 public data:^integer;
 function ToString:string;override;
 begin Result:='pointer';end;
end;
CallbackText=record
 public callback:()->integer;
 function ToString:string;override;
 begin Result:='callback';end;
end;
TextRow=array of PointerText;
begin
 var first:PointerText;var second:CallbackText;
 Writeln(first,'|',second);
 var a:=Arr(first);Arrays.WritelnArray&<PointerText>(a,'|');
 var b:=Arr(second);Arrays.WritelnArray&<CallbackText>(b,'|');
 var outer:=new TextRow[1];outer[0]:=a;Writeln(outer);
end.

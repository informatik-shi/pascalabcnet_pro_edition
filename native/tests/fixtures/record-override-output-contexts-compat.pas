program RecordOverrideOutputContexts;
uses Arrays;
type PointerText=record
 public data:^integer;
 function ToString:string;override;
 begin Result:='pointer';end;
end;
Container=record public child:PointerText;end;
Holder=class public child:PointerText;end;
begin
 var value:PointerText;var containerValue:Container;
 Writeln(containerValue,'|',new Holder);
 var matrix:=new PointerText[1,2];
 Arrays.WriteMatrix&<PointerText>(matrix,9);Writeln('|');
 Seq&<PointerText>(value,value).Print('|');Writeln('|');
 Writeln(ObjectToString(value));
 var output:Text;Assign(output,'record-override-output.txt');Rewrite(output);
 Write(output,value);Close(output);
 Writeln(ReadAllText('record-override-output.txt'));DeleteFile('record-override-output.txt');
end.

program InterfacePascalOutput;
uses Arrays;
type IValue=interface function ReadValue:integer;end;
ClassValue=class(IValue)
 public n:integer;
 constructor Create(value:integer);begin n:=value;end;
 function ReadValue:integer:=n;
 function ToString:string;override;
 begin Inc(n);Result:='C'+n.ToString;end;
end;
RecordValue=record(IValue)
 public n:integer;
 function ReadValue:integer:=n;
 function ToString:string;override;
 begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var sourceRecord:RecordValue;sourceRecord.n:=10;
 var classObject:=new ClassValue(1);var first:IValue:=classObject;
 var second:IValue:=sourceRecord;
 Writeln(first,'|',second,'|',second.ReadValue,'|',sourceRecord.n);
 var data:=new IValue[3](first,second,nil);Writeln(data);
 Writeln(second.ReadValue,'|',classObject.n,'|',sourceRecord.n);
 Arrays.WritelnArray&<IValue>(data,'|');
 Writeln(second.ReadValue,'|',classObject.n);
 var output:Text;Assign(output,'interface-pascal-output.txt');Rewrite(output);
 Write(output,first,'|',second);Close(output);
 Writeln(ReadAllText('interface-pascal-output.txt'));DeleteFile('interface-pascal-output.txt');
 Writeln(second.ReadValue,'|',classObject.n);
end.

program InterfaceObjectTextMethods;
uses System.Collections.Generic;
type TextFunction=()->string;
IValue=interface function ReadValue:integer;end;
RecordValue=record(IValue)
 public n:integer;
 function ReadValue:integer:=n;
 function ToString:string;override;begin Inc(n);Result:='R'+n.ToString;end;
end;
begin
 var original:RecordValue;original.n:=10;var target:IValue:=original;
 Writeln(target.ToString,'|',target.ReadValue,'|',original.n);
 var first:TextFunction:=target.ToString;var second:TextFunction:=target.ToString;
 var equal:=EqualityComparer&<TextFunction>.Default;
 Writeln(first(),'|',second(),'|',target.ReadValue,'|',equal.Equals(first,second));
end.

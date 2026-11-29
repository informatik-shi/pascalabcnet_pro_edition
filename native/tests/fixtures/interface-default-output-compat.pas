program InterfaceDefaultOutput;
uses System;
type IValue=interface function ReadValue:integer;end;
PlainRecord=record(IValue)
 public n:integer;link:IValue;
 function ReadValue:integer:=n;
end;
PlainClass=class(IValue)
 public n:integer;link:IValue;
 function ReadValue:integer:=n;
end;
Wrapper=record public item:IValue;end;
Holder=class public item:IValue;end;
begin
 var value:PlainRecord;value.n:=3;var recordView:IValue:=value;
 var classValue:=new PlainClass;classValue.n:=2;var classView:IValue:=classValue;
 Writeln(recordView,'|',classView);
 var wrapperValue:Wrapper;wrapperValue.item:=recordView;Writeln(wrapperValue);
 var holderValue:=new Holder;holderValue.item:=recordView;Writeln(holderValue);
 classValue.link:=classView;Writeln(classView);
 var number:IComparable:=5;var textValue:IComparable:='abc';var flag:IComparable:=True;
 Writeln(number,'|',textValue,'|',flag);
 Writeln(new IComparable[4](number,textValue,flag,nil));
 Writeln(ObjectToString(recordView));
end.

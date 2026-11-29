program RuntimeTypeNamePriority;
uses System;
type ValueRecord=record public function GetType:integer:=7;end;
RequiredRecord=record public function GetType(value:integer):integer:=value+1;end;
BaseValue=class public function GetType:integer:=9;end;
DerivedValue=class(BaseValue) end;
RequiredClass=class public function GetType(value:integer):integer:=value+2;end;
begin
 var item:ValueRecord;var saved:()->integer:=item.GetType;Writeln(item.GetType,'|',saved());
 var derived:=new DerivedValue;var derivedSaved:()->integer:=derived.GetType;Writeln(derived.GetType,'|',derivedSaved());
 var required:RequiredRecord;var recordType:()->System.Type:=required.GetType;Writeln(required.GetType(1),'|',required.GetType=typeof(RequiredRecord),'|',recordType()=typeof(RequiredRecord));
 var owner:=new RequiredClass;var classType:()->System.Type:=owner.GetType;Writeln(owner.GetType(1),'|',owner.GetType=typeof(RequiredClass),'|',classType()=typeof(RequiredClass));
end.

program SavedRuntimeTypes;
uses System;
type ValueRecord=record n:integer;end;
OwnerValue=class end;
DerivedValue=class(OwnerValue) end;
Shade=(Red,Blue);
FixedValue=array[1..2] of integer;DynamicValue=array of integer;Pair=Tuple<integer,string>;
begin
 var scalarValue:=1;var scalar:()->System.Type:=scalarValue.GetType;
 var textValue:='abc';var text:()->System.Type:=textValue.GetType;
 var number:=int64(2);var wide:()->System.Type:=number.GetType;
 Writeln(scalar()=typeof(integer),'|',text()=typeof(string),'|',wide()=typeof(int64));
 var item:ValueRecord;var recordType:()->System.Type:=item.GetType;Writeln(recordType()=typeof(ValueRecord));
 var owner:OwnerValue:=new DerivedValue;var ownerType:()->System.Type:=owner.GetType;owner:=new OwnerValue;Writeln(ownerType()=typeof(DerivedValue));
 var arrayValue:=Arr(1,2);var arrayType:()->System.Type:=arrayValue.GetType;Writeln(arrayType()=typeof(DynamicValue));
 var tupleValue:=(1,'text');var tupleType:()->System.Type:=tupleValue.GetType;Writeln(tupleType()=typeof(Pair));
 var descriptor:=typeof(integer);var descriptorType:()->System.Type:=descriptor.GetType;Writeln(descriptorType()=typeof(integer).GetType);
 var color:=Red;var colorType:()->System.Type:=color.GetType;Writeln(colorType()=typeof(Shade));
 var fixedArray:FixedValue;var fixedType:()->System.Type:=fixedArray.GetType;Writeln(fixedType()=typeof(FixedValue));
end.

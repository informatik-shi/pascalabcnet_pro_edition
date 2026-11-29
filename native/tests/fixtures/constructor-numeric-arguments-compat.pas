program ConstructorNumericArguments;
uses System;
type
 BaseValue=class
  value:byte;
  constructor(input:byte);begin value:=input;end;
 end;
 DerivedValue=class(BaseValue)
  constructor(input:integer);begin inherited Create(input);end;
 end;
 PackedValue=class
  values:array of byte;
  constructor(params input:array of byte);begin values:=input;end;
 end;
 FloatValue=class
  value:single;
  constructor(input:single);begin value:=input;end;
 end;
 RecordValue=record
  value:smallint;
  constructor(input:smallint);begin value:=input;end;
 end;
var calls:integer;
function NextValue:integer;begin calls+=1;Result:=-1;end;
begin
 var negative:integer:=-1;var wide:int64:=65537;
 var baseItem:=new BaseValue(negative);Writeln(baseItem.value);
 var derivedItem:=new DerivedValue(negative);Writeln(derivedItem.value);
 var packedItem:=new PackedValue(negative,wide);Writeln(packedItem.values[0],'|',packedItem.values[1]);
 var floatItem:=new FloatValue(Double.MaxValue);Writeln(floatItem.value.ToString('R'));
 var recordItem:=new RecordValue(wide);Writeln(recordItem.value);
 var onceItem:=new BaseValue(NextValue);Writeln(onceItem.value,'|',calls);
end.
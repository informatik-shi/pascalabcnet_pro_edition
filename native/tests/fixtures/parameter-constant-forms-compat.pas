program ParameterConstantForms;
uses System;
const KnownNumber=13;
type Shade=(ShadeRed,ShadeGreen);Probe=class
public
 function ReadLiteral(IndexValue:integer:=7):integer:=0;
 property Literal[position:integer]:integer read ReadLiteral;
 function ReadCast(IndexValue:integer:=integer(7)):integer:=0;
 property Cast[position:integer]:integer read ReadCast;
 function ReadByteCast(IndexValue:byte:=byte(7)):integer:=0;
 property ByteCast[position:byte]:integer read ReadByteCast;
 function ReadOrdValue(IndexValue:integer:=Ord('A')):integer:=0;
 property OrdValue[position:integer]:integer read ReadOrdValue;
 function ReadSuccValue(IndexValue:integer:=Succ(2)):integer:=0;
 property SuccValue[position:integer]:integer read ReadSuccValue;
 function ReadPredValue(IndexValue:integer:=Pred(2)):integer:=0;
 property PredValue[position:integer]:integer read ReadPredValue;
 function ReadAbsValue(IndexValue:integer:=Abs(-2)):integer:=0;
 property AbsValue[position:integer]:integer read ReadAbsValue;
 function ReadSqrValue(IndexValue:integer:=integer(Sqr(3))):integer:=0;
 property SqrValue[position:integer]:integer read ReadSqrValue;
 function ReadNamed(IndexValue:integer:=KnownNumber):integer:=0;
 property Named[position:integer]:integer read ReadNamed;
 function ReadObjectNumber(IndexValue:Object:=7):integer:=0;
 property ObjectNumber[position:Object]:integer read ReadObjectNumber;
 function ReadObjectText(IndexValue:Object:='hello'):integer:=0;
 property ObjectText[position:Object]:integer read ReadObjectText;
 function ReadObjectEnum(IndexValue:Object:=ShadeGreen):integer:=0;
 property ObjectEnum[position:Object]:integer read ReadObjectEnum;
 function ReadObjectNull(IndexValue:Object:=nil):integer:=0;
 property ObjectNull[position:Object]:integer read ReadObjectNull;
 function ReadDefaultInSum(IndexValue:integer:=1+default(integer)):integer:=0;
 property DefaultInSum[position:integer]:integer read ReadDefaultInSum;
end;
begin
 foreach var p in typeof(Probe).GetProperties do begin
  var parameter:=p.GetIndexParameters[0];
  Writeln(p.Name,'|',parameter.IsOptional,'|',parameter.HasDefaultValue);
  var value:=parameter.DefaultValue;
  if value=nil then Writeln('nil') else Writeln(value.GetType.Name,'|',value.ToString);
 end;
end.

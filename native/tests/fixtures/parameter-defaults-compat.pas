program ParameterDefaultShape;
uses System,System.Reflection;
var calls:integer;
function Next:integer;
begin Inc(calls);Result:=99;end;
type IMarker=interface function ReadMarker:integer;end;
 Marker=class(IMarker) public function ReadMarker:integer:=5;end;
 Shade=(ShadeRed,ShadeGreen);Payload=class end;
Probe=class
public
 function ReadPlain(IndexValue:integer):integer:=0;
 property Plain[position:integer]:integer read ReadPlain;
 function ReadNumber(IndexValue:integer:=2+5):integer:=IndexValue;
 property Number[position:integer]:integer read ReadNumber;
 function ReadBooleanValue(IndexValue:boolean:=True):integer:=0;
 property BooleanValue[position:boolean]:integer read ReadBooleanValue;
 function ReadCharValue(IndexValue:char:='A'):integer:=0;
 property CharValue[position:char]:integer read ReadCharValue;
 function ReadText(IndexValue:string:='hello'):integer:=0;
 property Text[position:string]:integer read ReadText;
 function ReadNullText(IndexValue:string:=nil):integer:=0;
 property NullText[position:string]:integer read ReadNullText;
 function ReadEnumValue(IndexValue:Shade:=ShadeGreen):integer:=0;
 property EnumValue[position:Shade]:integer read ReadEnumValue;
 function ReadNullClass(IndexValue:Payload:=nil):integer:=0;
 property NullClass[position:Payload]:integer read ReadNullClass;
 function ReadNullArray(IndexValue:array of integer:=nil):integer:=0;
 property NullArray[position:array of integer]:integer read ReadNullArray;
 function ReadDynamic(IndexValue:integer:=Next):integer:=IndexValue;
 property Dynamic[position:integer]:integer read ReadDynamic;
 function ReadDefaultInteger(IndexValue:integer:=default(integer)):integer:=0;
 property DefaultInteger[position:integer]:integer read ReadDefaultInteger;
 function ReadDecimalValue(IndexValue:decimal:=decimal(1.5)):integer:=0;
 property DecimalValue[position:decimal]:integer read ReadDecimalValue;
 function ReadGuidValue(IndexValue:System.Guid:=default(System.Guid)):integer:=0;
 property GuidValue[position:System.Guid]:integer read ReadGuidValue;
 function ReadDateValue(IndexValue:System.DateTime:=default(System.DateTime)):integer:=0;
 property DateValue[position:System.DateTime]:integer read ReadDateValue;
 function ReadLargeValue(IndexValue:BigInteger:=123):integer:=0;
 property LargeValue[position:BigInteger]:integer read ReadLargeValue;
end;
procedure PrintValue(labelText:string;value:Object);
begin
 if value=nil then Writeln(labelText,'|nil') else Writeln(labelText,'|',value.GetType.Name,'|',value.ToString);
end;
begin
 foreach var p in typeof(Probe).GetProperties do begin
  var parameter:=p.GetIndexParameters[0];
  Writeln(p.Name,'|',parameter.IsIn,'|',parameter.IsOut,'|',parameter.IsOptional,'|',parameter.HasDefaultValue);
  PrintValue('value',parameter.DefaultValue);
  PrintValue('raw',parameter.RawDefaultValue);
 end;
 Writeln('calls|',calls);
 var instance:=new Probe;
 Writeln('number|',instance.ReadNumber);
 Writeln('dynamic|',instance.ReadDynamic,'|',calls);
 var markerValue:IMarker:=new Marker;
 Writeln('marker|',markerValue.ReadMarker);
end.

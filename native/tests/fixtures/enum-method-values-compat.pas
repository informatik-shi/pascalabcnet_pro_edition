program EnumMethodValues;
uses System;
type Color=(Red,Green,Blue);
[Flags] Bits=(None=0,One=1,Two=2,Four=4);
begin
  var currentColor:=Color.Green;var name:()->string:=currentColor.ToString;var formatValue:string->string:=currentColor.ToString;
  currentColor:=Color.Red;Writeln(name(),'|',formatValue('D'),'|',formatValue('X'));
  var mask:=Bits.One or Bits.Four;var flags:string->string:=mask.ToString;mask:=Bits.None;
  Writeln(flags('G'),'|',flags('F'),'|',flags('D'));
end.